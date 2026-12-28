
#include "dictionary.h"
#include "speech.h"
#include <array>
#include <cassert>
using namespace std;
const string levels[] = {"基础", "中考", "高考", "四级", "六级",
                         "考研", "雅思", "托福", "GRE"};
const string titles[] = {"英汉查词", "单词复习", "英文打字", "口算练习"};
const string hints[] = {"输入英文前缀查找单词", "先回想词义再翻面核对",
                        "照着上屏的单词输入", "算出结果后输入答案"};
const string labels[] = {"LOOK UP", "FLASH CARDS", "TYPING", "MATH"};
void label(Canvas &c, string s, int x, int y, int n, uint32_t color) {
  if (s.empty())
    return;
  if (all_of(s.begin(), s.end(), [](unsigned char ch) { return ch < 128; })) {
    c.text(s, x, y, n, color, true, 1, 526);
    return;
  }
  vector<uint32_t> v;
  utf8Decode(s, v);
  int width = 0;
  for (auto cp : v)
    width += cp < 128 ? n * 3 / 5 : n;
  int left = c.U(x - width / 2), d = c.U(n);
  for (auto cp : v) {
    int adv = cp < 128 ? n * 3 / 5 : n;
    auto it = dict.glyphs.find(cp);
    const auto &g = it == dict.glyphs.end() ? dict.glyphs.at('?') : it->second;
    for (int j = 0; j < d; j++)
      for (int i = 0; i < d; i++)
        c.blend(left + i - c.U((n - adv) / 2), c.U(y) + j, color,
                g[j * 32 / d * 32 + i * 32 / d]);
    left += c.U(adv);
  }
}
vector<string> wrap(string_view s, int limit = 22) {
  vector<string> lines;
  string line;
  for (size_t i = 0, count = 0; i < s.size();) {
    unsigned char ch = s[i];
    int len = ch < 128 ? 1 : ch < 224 ? 2 : ch < 240 ? 3 : 4;
    line += s.substr(i, len);
    i += len;
    if (++count == size_t(limit)) {
      lines.push_back(line);
      line.clear();
      count = 0;
    }
  }
  if (!line.empty())
    lines.push_back(line);
  return lines;
}
struct Zone {
  int x, y, w, h;
  string action;
};
#include "hanzi.h"
#include "mandarin.h"
struct App {
  bool quit = false, flip = false;
  int mode = -1, sel = 0, pos = 6, score = 0, total = 0, a = 8, b = 7, op = 0;
  string input, msg;
  vector<Zone> zones;
  mt19937 rng{(unsigned)time(nullptr)};
  int deck = 0, prefix = 1, match = 0, page = 0;
  bool spell = false, test = false;
  array<int, 9> saved{};
  string state;
  void restore(string path) {
    state = path;
    ifstream f(path);
    if (!(f >> deck >> prefix) || deck < 0 || deck > 8 || prefix < 1 ||
        prefix > 2) {
      deck = 0;
      prefix = 1;
      return;
    }
    for (int i = 0; i < 9; i++)
      if (!(f >> saved[i]) || saved[i] < 0 ||
          saved[i] >= int(dict.decks[i].size()))
        saved[i] = 0;
  }
  void save() {
    if (state.empty())
      return;
    ofstream f(state + ".tmp");
    f << deck << " " << prefix;
    for (auto p : saved)
      f << " " << p;
    f.close();
    if (f)
      rename((state + ".tmp").c_str(), state.c_str());
  }
  int count() { return dict.decks[deck].size(); }
  const Record &card() { return dict.entries[dict.decks[deck][pos]]; }
  string target() { return string(card().key); }
  void reset() {
    input.clear();
    msg.clear();
    flip = false;
    page = match = 0;
  }
  void moveWord(int step) {
    reset();
    pos = (pos + step + count()) % count();
    if (mode == 1) {
      saved[deck] = pos;
      save();
    }
  }
  void next() {
    if (mode != 3) {
      moveWord(1);
      return;
    }
    reset();
    a = 1 + rng() % 12;
    b = 1 + rng() % 12;
    op = rng() % 3;
    if (op == 1 && a < b)
      swap(a, b);
  }
  const Record *current() {
    if (mode == 0) {
      auto [lo, hi] = dict.find(input);
      return input.empty() || lo + match >= hi ? nullptr
                                               : &dict.entries[lo + match];
    }
    return mode == 1 || mode == 2 ? &card() : nullptr;
  }
  void pronounce() {
    auto r = current();
    if (!r) {
      msg = "请先输入单词";
      return;
    }
    msg = speak(string(r->word), test) ? "已朗读" : "音频不可用";
  }
  int answer() { return op == 0 ? a + b : op == 1 ? a - b : a * b; }
  void act(string k) {
    if (k == "返回") {
      zones.clear();
      if (mode == 1 && spell) {
        spell = false;
        reset();
        return;
      }
      if (mode < 0)
        quit = true;
      mode = -1;
      return;
    }
    if (mode < 0) {
      if (k.size() != 1 || k[0] < '0' || k[0] > '3')
        return;
      mode = sel = k[0] - '0';
      score = total = 0;
      reset();
      spell = false;
      pos = mode == 1 ? saved[deck] : 0;
      zones.clear();
      return;
    }
    if (k == "发音") {
      pronounce();
      return;
    }
    if (k == "释义") {
      auto r = current();
      if (r) {
        page =
            mode == 1 && !flip
                ? 0
                : (page + 1) % max(1, int((wrap(r->meaning).size() + 2) / 3));
        flip = true;
      }
      return;
    }
    if (mode == 0 && (k == "上词" || k == "下词")) {
      auto [lo, hi] = dict.find(input);
      int n = hi - lo;
      if (n)
        match = (match + (k == "上词" ? -1 : 1) + n) % n;
      page = 0;
      msg.clear();
      return;
    }
    if (mode == 1) {
      if (k == "换词库" || k == "前词库") {
        deck = (deck + (k == "换词库" ? 1 : 8)) % 9;
        pos = saved[deck];
        score = total = 0;
        reset();
        save();
        return;
      }
      if (k == "拼写") {
        score = total = 0;
        spell = true;
        reset();
        zones.clear();
        return;
      }
      if (k == "一字母" || k == "二字母") {
        prefix = 3 - prefix;
        reset();
        save();
        return;
      }
      if (k == "翻面") {
        flip = !flip;
        page = 0;
        return;
      }
      if (k == "上一个" || k == "下一个") {
        moveWord(k == "下一个" ? 1 : -1);
        return;
      }
      if (!spell)
        return;
    }
    if (k == "删除" || k == "清空") {
      if (k == "清空")
        input.clear();
      else if (!input.empty())
        input.pop_back();
      match = page = 0;
      msg.clear();
      return;
    }
    if (k == "确认" && mode != 0) {
      if (input.empty())
        return;
      total++;
      string expected =
          mode == 3 ? to_string(answer()) : target().substr(spell ? prefix : 0);
      if (input == expected) {
        bool audioOK = !spell || speak(string(card().word), false);
        score++;
        next();
        msg = audioOK ? "答对了" : "正确但音频不可用";
      } else {
        input.clear();
        msg = "再试一次";
      }
      return;
    }
    size_t limit = mode == 0   ? 64
                   : mode == 3 ? 3
                               : target().size() - (spell ? prefix : 0);
    if (k.size() == 1 && input.size() < limit) {
      input += k;
      match = page = 0;
      msg.clear();
    }
  }
  void onKey(Key k) {
    if (hanzi.active) {
      hanzi.onKey(k);
      return;
    }
    if (mode < 0 && !chinese.active && k == Key::L) {
      hanzi.open();
      return;
    }
    if (chinese.active) {
      chinese.onKey(k);
      return;
    }
    if (mode < 0 && (k == Key::X || k == Key::Y)) {
      chinese.open(k == Key::Y);
      return;
    }
    if (k == Key::B) {
      act("返回");
      return;
    }
    if (mode < 0) {
      if (k == Key::UP || k == Key::DOWN)
        sel ^= 2;
      if (k == Key::LEFT || k == Key::RIGHT)
        sel ^= 1;
      if (k == Key::A || k == Key::START)
        act(to_string(sel));
    } else if (k == Key::Y && mode != 3)
      pronounce();
    else if (k == Key::X)
      act("删除");
    else if (mode == 0) {
      if (k == Key::LEFT)
        act("上词");
      if (k == Key::RIGHT)
        act("下词");
      if (k == Key::A)
        act("释义");
    } else if (mode == 1 && !spell) {
      if (k == Key::LEFT)
        act("上一个");
      if (k == Key::RIGHT)
        act("下一个");
      if (k == Key::L)
        act("前词库");
      if (k == Key::R)
        act("换词库");
      if (k == Key::A)
        act("翻面");
      if (k == Key::START)
        act("拼写");
    } else if (k == Key::A)
      act("确认");
  }
  void onTouch(int x, int y) {
    if (hanzi.active) {
      hanzi.touch(x, y);
      return;
    }
    if (chinese.active) {
      chinese.touch(x, y, true);
      return;
    }
    if (mode < 0 && y >= 383 && y < 457 && x >= 22 && x < 618) {
      if (x >= 424)
        hanzi.open();
      else
        chinese.open(x >= 223);
      return;
    }
    for (auto &z : zones)
      if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) {
        act(z.action);
        return;
      }
  }
  void render(Canvas &t, Canvas &c) {
    if (hanzi.active) {
      hanzi.render(t, c);
      return;
    }
    if (chinese.active) {
      chinese.render(t, c);
      return;
    }
    zones.clear();
    drawBase(t);
    drawBase(c);
    auto accent = gLight ? gAccent.dark : gAccent.band;
    auto btn = [&](int x, int y, int w, int h, string s, bool hi = false) {
      zones.push_back({x, y, w, h, s});
      c.box(x, y, w, h, cardStyle(hi));
      label(c, s, x + w / 2, y + h / 2 - 14, 28, hi ? accent : C_INK);
    };
    int m = mode < 0 ? sel : mode;
    t.text("BANANA / STUDY", 26, 25, 25, accent, true);
    t.text(mode < 0 ? "HOME" : labels[m], 612, 25, 24, C_INK, true, 2);
    t.box(20, 70, 600, 382, sheetStyle());
    t.box(36, 87, 568, 344, cardStyle(false));
    label(t,
          mode < 0 ? "学习中心"
          : spell  ? "补全拼写"
                   : titles[m],
          320, 111, 32, C_INK);
    auto line = [&](string s, int y, int n, uint32_t col) {
      label(t, s, 320, y, n, col);
    };
    if (mode < 0) {
      for (int i = 0; i < 4; i++)
        t.box(213 + i * 55, 177, 48, 12, chipStyle(i == m));
      line(titles[m], 218, 48, accent);
      line(hints[m], 294, 25, C_INK);
      line(to_string(dict.entries.size()) + " WORDS   /   OFFLINE", 369, 23,
           C_MUTED);
    } else if (mode == 0 || mode == 1) {
      auto r = current();
      if (!r) {
        line(input.empty() ? "输入英文单词" : "没有匹配的词条", 213, 30,
             accent);
        line("左右切换词条", 285, 23, C_MUTED);
      } else if (spell) {
        string shown = target().substr(0, prefix) + input;
        line(shown + string(target().size() - shown.size(), '_'), 165, 39,
             accent);
        auto lines = wrap(r->meaning);
        for (int i = 0; i < 2 && i < int(lines.size()); i++)
          line(lines[i], 230 + i * 31, 23, C_INK);
        line(msg.empty() ? "补齐剩余字母" : msg, 309, 23, accent);
        line("SCORE  " + to_string(score) + " / " + to_string(total), 365, 22,
             C_MUTED);
      } else {
        line(wrap(r->word, 28).front(), 158, r->word.size() > 18 ? 26 : 38,
             accent);
        if (!r->ipa.empty())
          line(wrap(r->ipa, 24)[0], 212, 21, C_MUTED);
        auto lines = wrap(r->meaning);
        int pages = (lines.size() + 2) / 3;
        if (mode == 0 || flip) {
          for (int i = 0; i < 3 && page * 3 + i < int(lines.size()); i++)
            line(lines[page * 3 + i], 252 + i * 32, 23, C_INK);
        } else
          line("点击翻面查看词义", 279, 26, C_MUTED);
        auto [lo, hi] = dict.find(input);
        string num = mode == 0
                         ? to_string(match + 1) + " / " + to_string(hi - lo)
                         : to_string(pos + 1) + " / " + to_string(count());
        if ((mode == 0 || flip) && pages > 1)
          num += "    PAGE " + to_string(page + 1) + "/" + to_string(pages);
        line(num, 371, 21, C_MUTED);
      }
    } else {
      line(mode == 2
               ? target()
               : to_string(a) + " " + "+-x"[op] + " " + to_string(b) + " = ?",
           171, 46, accent);
      line(input + "_", 245, 35, C_INK);
      line(msg, 309, 25, accent);
      line("SCORE  " + to_string(score) + " / " + to_string(total), 370, 24,
           C_MUTED);
    }
    if (mode == 0) {
      label(c,
            input.empty()
                ? "输入英文"
                : input.substr(input.size() > 19 ? input.size() - 19 : 0) + "_",
            320, 22, 27, accent);
    } else if (mode == 1) {
      label(c, levels[deck], 100, 24, 27, accent);
      label(c, spell ? "补全拼写" : "单词复习", 320, 24, 26, C_INK);
    } else
      label(c, mode < 0 ? "选择学习项目" : titles[m], 320, 26, 28, C_INK);
    if (!msg.empty() && mode >= 0 && mode != 3 && !spell)
      label(c, msg, 526, 27, 19, C_MUTED);
    if (mode < 0) {
      for (int i = 0; i < 4; i++) {
        int x = 22 + 302 * (i % 2), y = 76 + 151 * (i / 2);
        zones.push_back({x, y, 292, 139, to_string(i)});
        c.box(x, y, 292, 139, cardStyle(i == sel));
        c.text("0" + to_string(i + 1), x + 18, y + 12, 21, accent, true);
        label(c, titles[i], x + 146, y + 43, 32, i == sel ? accent : C_INK);
        label(c, labels[i], x + 146, y + 91, 21, C_MUTED);
      }
      string names[] = {"中文学习", "拼音字典", "汉语字典"};
      string shortcuts[] = {"X   Chinese", "Y   Pinyin", "L   Hanzi"};
      for (int i = 0; i < 3; i++) {
        int x = 22 + 201 * i;
        c.box(x, 383, 192, 74, cardStyle(false));
        c.text(shortcuts[i], x + 96, 393, 20, C_INK, true, 1);
        label(c, names[i], x + 96, 420, 21, accent);
      }
      return;
    }
    if (mode == 1 && !spell) {
      btn(24, 77, 288, 88, "换词库");
      btn(328, 77, 288, 88, "拼写", true);
      btn(24, 178, 288, 88, "翻面", true);
      btn(328, 178, 288, 88, "发音");
      btn(24, 279, 288, 80, "上一个");
      btn(328, 279, 288, 80, "下一个");
      btn(24, 374, 288, 78, "返回");
      btn(328, 374, 288, 78, "释义");
      return;
    }
    vector<string> rows =
        mode == 3 ? vector<string>{"123", "456", "789", "0"}
                  : vector<string>{"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    int h = mode == 3 ? 75 : 76;
    for (int j = 0; j < (int)rows.size(); j++) {
      int w = mode == 3 ? 192 : 60, x = 320 - rows[j].size() * w / 2;
      for (char ch : rows[j]) {
        btn(x + 3, 75 + j * h, w - 6, h - 8, string(1, ch));
        x += w;
      }
    }
    if (mode == 0) {
      btn(22, 305, 140, 65, "上词");
      btn(174, 305, 140, 65, "下词");
      btn(326, 305, 140, 65, "释义");
      btn(478, 305, 140, 65, "发音", true);
    } else if (spell) {
      btn(22, 305, 184, 65, prefix == 1 ? "一字母" : "二字母");
      btn(222, 305, 192, 65, "下一个");
      btn(430, 305, 184, 65, "发音", true);
    } else if (mode == 2)
      btn(22, 305, 592, 65, "发音");
    btn(22, 387, 184, 68, "返回");
    btn(222, 387, 192, 68, "删除");
    btn(430, 387, 184, 68, mode == 0 ? "清空" : "确认", true);
  }
};
int main(int argc, char **argv) {
  auto dir = filesystem::canonical("/proc/self/exe").parent_path();
  if (argc > 1 && string(argv[1]) == "--test")
    dir = filesystem::absolute(argv[0]).parent_path();
  auto cwd = filesystem::current_path();
  filesystem::current_path(dir);
  if (!dict.load() ||
      !chinese.load(dir, argc > 1 && string(argv[1]) == "--test") ||
      !hanzi.load(dir, argc > 1 && string(argv[1]) == "--test")) {
    fprintf(stderr, "Missing study resources\n");
    return 1;
  }
  filesystem::current_path(cwd);
  auto st = loadSettings("/data");
  applyAccent(st.accent);
  applyTheme(st.theme);
  App app;
  if (argc > 1 && string(argv[1]) == "--test") {
    for (int w : {640, 1024}) {
      applyTheme(w == 640 ? "dark" : "light");
      int h = w * 3 / 4;
      vector<uint32_t> buf(w * h * 2);
      Canvas top, bot;
      top.w = bot.w = w;
      top.h = bot.h = h;
      top.s = bot.s = w / 640.f;
      top.px = buf.data();
      bot.px = buf.data() + w * h;
      auto shot = [&](string id) {
        app.render(top, bot);
        auto both = top;
        both.h *= 2;
        assert(writePPM(to_string(w) + "-" + id + ".ppm", both));
      };
      app = App();
      app.test = true;
      app.state = "test-progress.txt";
      shot("home");
#include "hanzi_test.inc"
#include "mandarin_test.inc"
      app.onTouch(100, 120);
      shot("lookup");
      app.onTouch(380, 258);
      assert(app.input == "b");
      for (char ch : string("anana"))
        app.act(string(1, ch));
      assert(app.current() && app.current()->word == "banana");
      app.onKey(Key::Y);
      assert(app.msg == "已朗读");
      shot("banana");
      app.act("清空");
      app.act("z");
      app.act("z");
      app.act("z");
      app.act("z");
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(480, 122);
      assert(app.mode == 1);
      shot("cards");
      app.act("换词库");
      app.act("换词库");
      app.act("换词库");
      assert(app.deck == 3);
      app.act("翻面");
      shot("cet4");
      app.onTouch(440, 112);
      assert(app.spell);
      shot("spell1");
      app.act("一字母");
      assert(app.prefix == 2);
      app.act("删除");
      assert(app.input.empty());
      shot("hint2");
      app.act("x");
      app.act("确认");
      assert(app.score == 0);
      shot("spell2");
      auto word = app.target();
      app.test = false;
      for (char ch : word.substr(2))
        app.act(string(1, ch));
      app.act("确认");
      assert(app.score == 1 && app.pos == 1 && app.msg == "答对了");
      App resumed;
      resumed.restore(app.state);
      resumed.act("1");
      assert(resumed.deck == 3 && resumed.pos == 1 && resumed.prefix == 2);
      remove(app.state.c_str());
      app.onKey(Key::B);
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(135, 300);
      shot("typing");
      assert(app.mode == 2);
      auto typed = app.target();
      for (char ch : typed)
        app.act(string(1, ch));
      app.onTouch(503, 420);
      assert(app.score == 1);
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(480, 300);
      assert(app.mode == 3);
      shot("math");
      app.act("1");
      app.act("5");
      app.act("确认");
      assert(app.score == 1);
      app.onKey(Key::B);
      app.onKey(Key::B);
      assert(app.quit);
    }
    return 0;
  }
  app.restore((dir / "progress.txt").string());
  const char *connector = getenv("BANANA_TOP");
  signal(SIGINT, onSignal);
  signal(SIGTERM, onSignal);
  signal(SIGPIPE, SIG_IGN);

  banana::Display disp;
  std::string err;
  if (!disp.open(connector ? connector : "DSI-2", err)) {
    fprintf(stderr, "banana-study: %s\n", err.c_str());
    return 1;
  }
  const int W = disp.width(), H = disp.height();
  std::vector<uint32_t> tb((size_t)W * H), bb((size_t)W * H);
  Canvas top, bot;
  top.px = tb.data();
  top.w = W;
  top.h = H;
  top.s = (float)W / 640.0f;
  bot.px = bb.data();
  bot.w = W;
  bot.h = H;
  bot.s = top.s;

  banana::Input in;
  in.open(W, H);

  bool dirty = true;
  while (!gQuit && !app.quit) {
    if ((chinese.active || hanzi.active) &&
        (chinese.sound.tick() || chinese.pad.animation || hanzi.pad.animation))
      dirty = true;
    if (dirty) {
      app.render(top, bot);
      const uint32_t *screens[2] = {top.px, bot.px};
      disp.present(screens);
      dirty = false;
    }
    std::vector<int> fds = in.fds();
    std::vector<struct pollfd> pfds;
    for (int fd : fds)
      pfds.push_back({fd, POLLIN, 0});
    int rc = poll(pfds.data(), pfds.size(),
                  (chinese.active || hanzi.active) &&
                          (chinese.sound.busy() || chinese.pad.animation ||
                           hanzi.pad.animation)
                      ? 25
                      : 500);
    if (rc < 0) {
      if (errno == EINTR)
        continue;
      break;
    }
    if (rc == 0)
      continue;
    float sc = (float)W / 640.0f;
    for (size_t i = 0; i < pfds.size() && i < fds.size(); i++) {
      if (!(pfds[i].revents & POLLIN))
        continue;
      in.read(fds[i], [&](const InputEvent &ev) {
        if (ev.type == InputEvent::TOUCH_POINT) {
          if (hanzi.point(lround(ev.x / sc), lround(ev.y / sc)))
            dirty = true;
          if (chinese.active && chinese.page == Mandarin::Write) {
            chinese.touch(lround(ev.x / sc), lround(ev.y / sc), false);
            dirty = true;
          }
          return;
        }
        if (ev.type == InputEvent::TOUCH_UP)
          app.onTouch((int)std::lround(ev.x / sc), (int)std::lround(ev.y / sc));
        else if (ev.type == InputEvent::PRESS)
          app.onKey(ev.key);
        dirty = true;
      });
    }
  }
  return 0;
}
