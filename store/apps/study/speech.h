#pragma once
#include <alsa/asoundlib.h>
#include <flite/flite.h>
#include <memory>
extern "C" cst_voice *register_cmu_us_slt(const char *);
static bool speak(const std::string &text, bool test) {
  static cst_voice *voice = [] {
    flite_init();
    return register_cmu_us_slt(nullptr);
  }();
  if (!voice || text.empty() || text.size() > 128)
    return false;
  std::unique_ptr<cst_wave, decltype(&delete_wave)> wav(
      flite_text_to_wave(text.c_str(), voice), delete_wave);
  if (!wav || wav->num_samples < 100 || wav->num_channels != 1)
    return false;
  if (test)
    cst_wave_save_riff(wav.get(), "banana.wav");
  snd_pcm_t *pcm = nullptr;
  if (snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0) < 0)
    return false;
  bool ok = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE,
                               SND_PCM_ACCESS_RW_INTERLEAVED, 1,
                               wav->sample_rate, 1, 120000) >= 0;
  int done = 0, retries = 2;
  while (ok && done < wav->num_samples) {
    auto n = snd_pcm_writei(pcm, wav->samples + done, wav->num_samples - done);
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
