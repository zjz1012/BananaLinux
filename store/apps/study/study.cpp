#include "data.h"
#include "platform.h"
#include <array>
#include <cassert>
using namespace std;
const string titles[] = {"英汉查词", "单词复习", "英文打字", "口算练习"};
const string hints[] = {"输入英文前缀查找单词", "先回想词义再翻面核对",
                        "照着上屏的单词输入", "算出结果后输入答案"};
const string labels[] = {"LOOK UP", "FLASH CARDS", "TYPING", "MATH"};
void label(Canvas &c, string s, int x, int y, int n, uint32_t color) {
  if (s.empty())
    return;
  if ((unsigned char)s[0] < 128) {
    c.text(s, x, y, n, color, true, 1);
    return;
  }
  vector<uint32_t> v;
  utf8Decode(s, v);
  int left = c.U(x) - c.U(n * v.size()) / 2, d = c.U(n);
  for (auto cp : v) {
    auto g = reinterpret_cast<const unsigned char *>(glyphs.at(cp));
    for (int j = 0; j < d; j++)
      for (int i = 0; i < d; i++)
        c.blend(left + i, c.U(y) + j, color, g[j * 48 / d * 48 + i * 48 / d]);
    left += d;
  }
}
struct Zone {
  int x, y, w, h;
  string action;
};
struct App {
  bool quit = false, flip = false;
  int mode = -1, sel = 0, pos = 6, score = 0, total = 0, a = 8, b = 7, op = 0;
  string input, msg;
  vector<Zone> zones;
  mt19937 rng{(unsigned)time(nullptr)};
  void next() {
    input.clear();
    msg.clear();
    flip = false;
    if (mode != 3) {
      pos = (pos + 1) % size(words);
      return;
    }
    a = 1 + rng() % 12;
    b = 1 + rng() % 12;
    op = rng() % 3;
    if (op == 1 && a < b)
      swap(a, b);
  }
  int answer() { return op == 0 ? a + b : op == 1 ? a - b : a * b; }
  void act(string k) {
    if (k == "返回") {
      if (mode < 0)
        quit = true;
      mode = -1;
      zones.clear();
      return;
    }
    if (mode < 0) {
      if (k.size() != 1 || k[0] < '0' || k[0] > '3') return;
      mode = sel = k[0] - '0';
      score = total = 0;
      input.clear();
      msg.clear();
      flip = false;
      pos = 6;
      return;
    }
    if (k == "删除") {
      if (input.size())
        input.pop_back();
      msg.clear();
      return;
    }
    if (k == "清空") {
      input.clear();
      msg.clear();
      return;
    }
    if (k == "翻面") {
      flip = !flip;
      return;
    }
    if (k == "上一个") {
      pos = (pos + size(words) - 1) % size(words);
      flip = false;
      return;
    }
    if (k == "下一个") {
      next();
      return;
    }
    if (k == "确认") {
      if (input.empty())
        return;
      total++;
      if (input == (mode == 2 ? words[pos].first : to_string(answer()))) {
        score++;
        next();
        msg = "答对了";
      } else {
        input.clear();
        msg = "再试一次";
      }
      return;
    }
    if (k.size() == 1 && input.size() < (mode == 3 ? 3 : 12)) {
      input += k;
      msg.clear();
    }
  }
  void onKey(Key k) {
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
    } else if (mode == 1) {
      if (k == Key::LEFT)
        act("上一个");
      if (k == Key::RIGHT)
        act("下一个");
      if (k == Key::A)
        act("翻面");
    } else if (k == Key::X)
      act("删除");
    else if (k == Key::A && mode >= 2)
      act("确认");
  }
  void onTouch(int x, int y) {
    for (auto &z : zones)
      if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) {
        act(z.action);
        return;
      }
  }
  void render(Canvas &t, Canvas &c) {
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
    label(t, mode < 0 ? "学习中心" : titles[m], 320, 111, 32, C_INK);
    auto line = [&](string s, int y, int n, uint32_t col) {
      label(t, s, 320, y, n, col);
    };
    if (mode < 0) {
      for (int i = 0; i < 4; i++)
        t.box(213 + i * 55, 177, 48, 12, chipStyle(i == m));
      line(titles[m], 218, 48, accent);
      line(hints[m], 294, 25, C_INK);
      line(to_string(size(words)) + " WORDS   /   OFFLINE", 369, 23, C_MUTED);
    } else if (mode == 0) {
      line(input + "_", 166, 38, accent);
      int y = 229;
      for (auto &p : words)
        if (p.first.find(input) == 0) {
          t.text(p.first, 96, y, 28, C_INK, true);
          label(t, p.second, 479, y, 26, C_INK);
          if ((y += 45) > 382)
            break;
        }
      if (y == 229)
        line("词表中没有匹配项", 276, 26, C_MUTED);
    } else if (mode == 1) {
      line(words[pos].first, 191, 52, accent);
      line(flip ? words[pos].second : "点击翻面查看词义", 283, 32, C_INK);
      line(to_string(pos + 1) + " / " + to_string(size(words)), 371, 24,
           C_MUTED);
    } else {
      line(mode == 2 ? words[pos].first
                     : to_string(a) + string(" ") + "+-x"[op] + " " +
                           to_string(b) + " = ?",
           171, 46, accent);
      line(input + "_", 245, 35, C_INK);
      line(msg, 309, 25, accent);
      line("SCORE  " + to_string(score) + " / " + to_string(total), 370, 24,
           C_MUTED);
    }
    label(c, mode < 0 ? "选择学习项目" : titles[m], 320, 26, 28, C_INK);
    if (mode < 0) {
      for (int i = 0; i < 4; i++) {
        int x = 22 + 302 * (i % 2), y = 76 + 151 * (i / 2);
        zones.push_back({x, y, 292, 139, to_string(i)});
        c.box(x, y, 292, 139, cardStyle(i == sel));
        c.text("0" + to_string(i + 1), x + 18, y + 12, 21, accent, true);
        label(c, titles[i], x + 146, y + 43, 32, i == sel ? accent : C_INK);
        label(c, labels[i], x + 146, y + 91, 21, C_MUTED);
      }
      c.text("D-PAD    SELECT       A    OPEN       B    EXIT", 320, 410, 22,
             C_INK, true, 1);
      return;
    }
    if (mode == 1) {
      btn(30, 89, 580, 167, "翻面", true);
      btn(30, 277, 280, 95, "上一个");
      btn(330, 277, 280, 95, "下一个");
      btn(30, 389, 580, 65, "返回");
      return;
    }
    vector<string> rows =
        mode == 3 ? vector<string>{"123", "456", "789", "0"}
                  : vector<string>{"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    int h = mode == 3 ? 75 : 100;
    for (int j = 0; j < (int)rows.size(); j++) {
      int w = mode == 3 ? 192 : 60, x = 320 - rows[j].size() * w / 2;
      for (char ch : rows[j]) {
        btn(x + 3, 75 + j * h, w - 6, h - 8, string(1, ch));
        x += w;
      }
    }
    btn(22, 387, 184, 68, "返回");
    btn(222, 387, 192, 68, "删除");
    btn(430, 387, 184, 68, mode == 0 ? "清空" : "确认", true);
  }
};
int main(int argc, char **argv) {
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
      shot("home");
      app.onTouch(100, 120);
      shot("lookup");
      app.onTouch(380, 310);
      assert(app.input == "b");
      shot("prefix");
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(480, 122);
      shot("cards");
      app.onTouch(300, 160);
      assert(app.flip);
      shot("flip");
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(135, 300);
      shot("typing");
      assert(app.mode == 2);
      for (char ch : string("banana"))
        app.act(string(1, ch));
      app.onTouch(503, 420);
      assert(app.score == 1);
      app.onKey(Key::B);
      app.render(top, bot);
      app.onTouch(480, 300);
      assert(app.mode == 3);
      app.a = 8; app.b = 7; app.op = 0;
      shot("math");
      app.act("1");
      app.act("5");
      app.act("确认");
      assert(app.score == 1);
      app.onKey(Key::B);
      app.render(top, bot);
      app.onKey(Key::B);
      app.render(top, bot);
      assert(app.quit);
    }
    return 0;
  }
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
    int rc = poll(pfds.data(), pfds.size(), 500);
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
