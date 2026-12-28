#pragma once
#include <alsa/asoundlib.h>
#include <array>
#include <future>
#include <thread>

using Samples = std::vector<int16_t>;
static bool playPCM(const Samples &data, int rate) {
  snd_pcm_t *pcm = nullptr;
  if (data.empty() ||
      snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
    return false;
  bool ok = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE,
                               SND_PCM_ACCESS_RW_INTERLEAVED, 1, rate, 1,
                               120000) >= 0;
  size_t done = 0;
  int retries = 2;
  while (ok && done < data.size()) {
    auto n = snd_pcm_writei(pcm, data.data() + done, data.size() - done);
    if (n > 0)
      done += n;
    else if (!n || !retries-- || snd_pcm_recover(pcm, n, 1) < 0)
      ok = false;
  }
  if (ok)
    ok = snd_pcm_drain(pcm) >= 0;
  snd_pcm_close(pcm);
  return ok;
}

// Frame autocorrelation for a visual pitch guide. Unvoiced frames are gaps.
using Contour = std::array<float, 96>;
static Contour pitchTrace(const Samples &data, int rate) {
  Contour out{};
  int win = rate / 25;
  if (data.size() < size_t(2 * win))
    return out;
  for (size_t i = 0; i < out.size(); i++) {
    int start = (data.size() - 2 * win) * i / (out.size() - 1);
    double best = 0.58;
    for (int lag = rate / 440; lag <= rate / 75; lag++) {
      double a = 0, b = 0, c = 0;
      for (int j = 0; j < win; j += 2) {
        double u = data[start + j], v = data[start + j + lag];
        a += u * u;
        b += v * v;
        c += u * v;
      }
      if (a < win * 2500.0 || b < win * 2500.0)
        continue;
      double quality = c / std::sqrt(a * b) - 0.12 * lag / (rate / 75);
      if (quality > best) {
        best = quality;
        out[i] = float(rate) / lag;
      }
    }
  }
  return out;
}

static int16_t decodeVoice(int value) {
  return std::copysign(
      (std::pow(256.0, std::abs(value) / 127.0) - 1) * 32767 / 255, value);
}
struct PracticeAudio {
  Samples model, take;
  Contour demo{}, user{};
  std::future<bool> player;
  snd_pcm_t *mic = nullptr;
  long long started = 0;
  std::string status = "Listen, then record your voice";
  bool busy() const { return player.valid() || mic; }
  void setModel(std::ifstream &file, int start, int length) {
    std::vector<int8_t> buf(length);
    file.clear();
    file.seekg(start);
    model.clear();
    if (!file.read((char *)buf.data(), length))
      return;
    for (int value : buf)
      model.push_back(decodeVoice(value));
    demo = pitchTrace(model, 11025);
  }
  void play(bool own, bool compare = false) {
    if (busy())
      return;
    if ((own || compare) && take.empty()) {
      status = "Record a take first";
      return;
    }
    status = compare ? "Playing model, then you"
             : own   ? "Playing your take"
                     : "Playing Mandarin";
    player = std::async(std::launch::async, [this, own, compare] {
      if (!own && !playPCM(model, 11025))
        return false;
      if (compare)
        std::this_thread::sleep_for(std::chrono::milliseconds(320));
      return !(own || compare) || playPCM(take, 16000);
    });
  }
  void finish(bool discard = false) {
    if (mic) {
      snd_pcm_drop(mic);
      snd_pcm_close(mic);
      mic = nullptr;
    }
    if (discard || take.size() < 3200) {
      take.clear();
      user = {};
      status = "Tap Record and speak";
      return;
    }
    user = pitchTrace(take, 16000);
    status =
        std::any_of(user.begin(), user.end(), [](float f) { return f > 0; })
            ? "Tap Compare to listen"
            : "Low signal - check mic";
  }
  void record() {
    if (mic) {
      finish();
      return;
    }
    if (player.valid())
      return;
    const char *overrideName = getenv("BANANA_STUDY_MIC");
    for (auto name : {overrideName ? overrideName : "default", "plughw:0,0",
                      "plughw:1,0"}) {
      if (snd_pcm_open(&mic, name, SND_PCM_STREAM_CAPTURE, SND_PCM_NONBLOCK) <
          0) {
        mic = nullptr;
        if (overrideName)
          break;
        continue;
      }
      if (snd_pcm_set_params(mic, SND_PCM_FORMAT_S16_LE,
                             SND_PCM_ACCESS_RW_INTERLEAVED, 1, 16000, 1,
                             160000) >= 0 &&
          snd_pcm_start(mic) >= 0) {
        take.clear();
        user = {};
        started = nowMs();
        status = "Recording - tap Stop";
        return;
      }
      snd_pcm_close(mic);
      mic = nullptr;
      if (overrideName)
        break;
    }
    status = "No microphone - check input";
  }
  bool tick() {
    if (player.valid() && player.wait_for(std::chrono::milliseconds(0)) ==
                              std::future_status::ready) {
      status = player.get() ? "Playback complete" : "Audio output unavailable";
      return true;
    }
    if (!mic)
      return false;
    int16_t chunk[1024] = {};
    for (int i = 0; i < 6; i++) {
      int n = snd_pcm_readi(mic, chunk, 1024);
      if (n == -EAGAIN || n == 0)
        break;
      if (n < 0) {
        if (n == -EPIPE && snd_pcm_prepare(mic) >= 0 && snd_pcm_start(mic) >= 0)
          break;
        finish(true);
        status = "Input stopped - check mic";
        return true;
      }
      take.insert(take.end(), chunk, chunk + n);
      if (take.size() >= 96000) {
        take.resize(96000);
        finish();
        break;
      }
    }
    if (mic && nowMs() - started >= 6200)
      finish();
    return true;
  }
  void clear() {
    if (player.valid())
      player.get();
    finish(true);
    status = "Listen, then record your voice";
  }
  ~PracticeAudio() { clear(); }
};
