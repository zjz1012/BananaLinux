#pragma once
#include "recognition.h"
#include <charconv>

struct HanziApp {
  struct Row {
    string_view word, original, py, num, rad, kind;
    int strokes, start, length;
  };
  enum View { Home, Keys, Ink, Radicals, Counts, Results, Detail, Trace };
  struct Screen {
    View view = Home;
    string title = "汉语字典", query;
    vector<int> hits;
    int pos = 0, page = 0;
  };
  vector<Screen> stack;
  Screen &ui() { return stack.back(); }
  bool active = false;
  bool loaded = false;
  string index;
  vector<Row> rows;
  ifstream body;
  map<unsigned, vector<int>> byChar;
  vector<string> radicals;
  vector<int> saved, recent;
  string file, status;
  vector<Zone> buttons;
  vector<string> lines;
  InkIndex matcher;
  Writing pad;
  vector<Stroke> drawing;
  int item() { return ui().hits.at(ui().pos); }
  const Row &current() { return rows[item()]; }
  static int number(string_view s) {
    int v = 0;
    from_chars(s.data(), s.data() + s.size(), v);
    return v;
  }
  string tag(int id) const {
    auto &r = rows[id];
    return string(r.original) + "\t" + string(r.py);
  }
  void writeLists() {
    if (file.empty())
      return;
    ofstream f(file + ".tmp");
    for (int i : saved)
      f << "S\t" << tag(i) << "\n";
    for (int i : recent)
      f << "R\t" << tag(i) << "\n";
    f.close();
    if (!f || rename((file + ".tmp").c_str(), file.c_str()))
      status = "未能保存";
  }
  void readLists() {
    saved.clear();
    recent.clear();
    ifstream f(file);
    if (!f)
      return;
    map<string, int> records;
    string s;
    while (getline(f, s))
      if (s.size() > 2)
        records[s.substr(2)] = -1;
    for (int i = 0; i < int(rows.size()); i++) {
      auto it = records.find(tag(i));
      if (it != records.end())
        it->second = i;
    }
    f.clear();
    f.seekg(0);
    while (getline(f, s))
      if (s.size() > 2 && records[s.substr(2)] >= 0)
        (s[0] == 'S' ? saved : recent).push_back(records[s.substr(2)]);
  }
  bool load(const filesystem::path &dir, bool test) {
    file = test ? "hanzi-test.txt" : (dir / "hanzi-notebook.txt").string();
    body.open(dir / "definitions.bin", ios::binary);
    ifstream in(dir / "hanzi.tsv", ios::binary | ios::ate);
    if (!in || !body || in.tellg() <= 0)
      return false;
    index.resize(in.tellg());
    in.seekg(0);
    if (!in.read(index.data(), index.size()))
      return false;
    string_view rest(index);
    rows.reserve(165000);
    map<string, int> radOrder;
    set<string> roots;
    while (!rest.empty()) {
      array<string_view, 9> f;
      for (int i = 0; i < 9; i++) {
        auto end = rest.find(i == 8 ? '\n' : '\t');
        if (end == rest.npos)
          return false;
        f[i] = rest.substr(0, end);
        rest.remove_prefix(end + 1);
      }
      Row r{f[0], f[1],         f[2],         f[3],        f[4],
            f[6], number(f[5]), number(f[7]), number(f[8])};
      if (r.kind == "字") {
        vector<unsigned> cp;
        utf8Decode(string(r.word), cp);
        if (cp.size() == 1)
          byChar[cp[0]].push_back(rows.size());
        if (r.original != r.word) {
          utf8Decode(string(r.original), cp);
          if (cp.size() == 1)
            byChar[cp[0]].push_back(rows.size());
        }
        if (!r.rad.empty())
          roots.insert(string(r.rad));
        radOrder[string(r.word)] = r.strokes;
      }
      rows.push_back(r);
    }
    radicals.assign(roots.begin(), roots.end());
    stable_sort(radicals.begin(), radicals.end(),
                [&](const string &a, const string &b) {
                  auto order = [&](const string &v) {
                    return radOrder.count(v) ? radOrder.at(v) : 99;
                  };
                  return order(a) < order(b);
                });
    if (test)
      remove(file.c_str());
    readLists();
    loaded = true;
    return true;
  }
  void push(View v, string title, vector<int> hits = {}) {
    stack.push_back({v, title, "", move(hits)});
    buttons.clear();
    status.clear();
  }
  void open() {
    active = true;
    stack.clear();
    push(Home, "汉语字典");
  }
  void back() {
    if (stack.size() == 1) {
      active = false;
      chinese.sound.clear();
      return;
    }
    if (ui().view == Trace || ui().view == Ink)
      pad.reset();
    stack.pop_back();
    buttons.clear();
    status.clear();
    if (ui().view == Detail)
      readPage(false);
    if (ui().title == "生字本") {
      ui().hits = saved;
      ui().pos = ui().page = 0;
    }
  }
  void readPage(bool remember) {
    auto &r = current();
    body.clear();
    body.seekg(r.start);
    string text(r.length, ' ');
    if (!body.read(text.data(), text.size()))
      text = "读取释义失败";
    lines.clear();
    istringstream f(text);
    string s;
    while (getline(f, s)) {
      auto chunk = wrap(s, 24);
      lines.insert(lines.end(), chunk.begin(), chunk.end());
    }
    if (lines.empty())
      lines.emplace_back("暂无释义");
    if (remember) {
      recent.erase(remove(recent.begin(), recent.end(), item()), recent.end());
      recent.insert(recent.begin(), item());
      if (recent.size() > 60)
        recent.resize(60);
      writeLists();
    }
  }
  void details(int pos) {
    auto &u = ui();
    if (pos < 0 || pos >= int(u.hits.size()))
      return;
    vector<int> h = u.hits;
    push(Detail, "字词释义", move(h));
    ui().pos = pos;
    readPage(true);
  }
  void search() {
    auto &u = ui();
    u.hits.clear();
    u.page = 0;
    if (u.query.empty())
      return;
    bool digits = u.query.find_first_of("12345") != string::npos;
    vector<int> extra;
    for (int i = 0; i < int(rows.size()); ++i) {
      auto &r = rows[i];
      if (u.title == "成语词典" && r.kind != "成")
        continue;
      if (u.title == "词语词典" && r.kind == "字")
        continue;
      int n = 0;
      bool ok = true, partial = false;
      for (char ch : r.num) {
        if (!digits && isdigit(ch))
          continue;
        if (n == int(u.query.size())) {
          partial = true;
          break;
        }
        if (u.query[n++] != ch) {
          ok = false;
          break;
        }
      }
      if (ok && n == int(u.query.size()))
        (partial ? extra : u.hits).push_back(i);
    }
    u.hits.insert(u.hits.end(), extra.begin(), extra.end());
  }
  void recognize() {
    auto &u = ui();
    u.hits.clear();
    u.page = 0;
    for (auto cp : matcher.rank(drawing)) {
      auto it = byChar.find(cp);
      if (it == byChar.end())
        continue;
      int i = it->second[0];
      if (find(u.hits.begin(), u.hits.end(), i) == u.hits.end())
        u.hits.push_back(i);
    }
  }
  bool point(int x, int y) {
    if (!active || (ui().view != Ink && ui().view != Trace))
      return false;
    return pad.point(x, y);
  }
  vector<unsigned> chars() {
    vector<unsigned> cp;
    utf8Decode(string(current().word), cp);
    return cp;
  }
  auto &paths() { return chinese.paths.at(chars()[pad.character]); }
  void touch(int x, int y) {
    if ((ui().view == Ink || ui().view == Trace) && !pad.pen.empty()) {
      pad.point(x, y);
      if (ui().view == Trace)
        pad.finish(paths());
      else {
        if (drawing.size() < 48) {
          if (pad.pen.size() == 1)
            pad.pen.push_back({pad.pen.front().x + 3, pad.pen.front().y + 3});
          drawing.push_back(move(pad.pen));
        }
        pad.pen.clear();
        recognize();
      }
      return;
    }
    for (auto &z : buttons)
      if (x >= z.x && x < z.x + z.w && y >= z.y && y < z.y + z.h) {
        act(z.action);
        return;
      }
  }
  int pages() {
    auto &u = ui();
    int count = u.view == Radicals ? radicals.size()
                : u.view == Counts ? 64
                : u.view == Detail ? lines.size()
                                   : u.hits.size();
    int size = u.view == Keys || u.view == Ink || u.view == Detail ? 6
               : u.view == Results                                 ? 12
                                                                   : 24;
    return max(1, (count + size - 1) / size);
  }
  void act(string key) {
    auto &u = ui();
    status.clear();
    if (key == "返回") {
      back();
      return;
    }
    if (key == "上页" || key == "下页") {
      u.page = (u.page + pages() + (key == "下页" ? 1 : -1)) % pages();
      return;
    }
    if (u.view == Home) {
      if (key == "手写查字") {
        drawing.clear();
        pad.reset();
        pad.guide = false;
        push(Ink, key);
      } else if (key == "拼音查字" || key == "成语词典" || key == "词语词典")
        push(Keys, key);
      else if (key == "笔画查字")
        push(Counts, key);
      else if (key == "部首查字")
        push(Radicals, key);
      else if (key == "生字本")
        push(Results, key, saved);
      else if (key == "查字历史")
        push(Results, key, recent);
      return;
    }
    if (key[0] == '#') {
      details(stoi(key.substr(1)));
      return;
    }
    if (u.view == Radicals || u.view == Counts) {
      vector<int> result;
      for (int i = 0; i < int(rows.size()); i++)
        if (rows[i].kind == "字" &&
            (u.view == Radicals ? rows[i].rad == key
                                : rows[i].strokes == number(key)))
          result.push_back(i);
      if (u.view == Radicals)
        stable_sort(result.begin(), result.end(), [&](int a, int b) {
          return rows[a].strokes < rows[b].strokes;
        });
      push(Results, key + (u.view == Counts ? "画" : "部"), move(result));
      return;
    }
    if (u.view == Keys) {
      if (key == "清空")
        u.query.clear();
      else if (key == "删除") {
        if (!u.query.empty())
          u.query.pop_back();
      } else if (key.size() == 1 && u.query.size() < 42)
        u.query += key;
      search();
      return;
    }
    if (u.view == Ink) {
      if (key == "清空")
        drawing.clear();
      if (key == "撤销" && !drawing.empty())
        drawing.pop_back();
      recognize();
      return;
    }
    if (u.view == Trace) {
      if (key == "演示")
        pad.animation = nowMs();
      if (key == "清空")
        pad.reset();
      if (key == "撤销" && !pad.ink.empty()) {
        pad.ink.pop_back();
        pad.status = "Try again";
      }
      if (key == "换字") {
        pad.character = (pad.character + 1) % chars().size();
        pad.reset();
      }
      return;
    }
    if (u.view != Detail)
      return;
    if (key == "上条" || key == "下条") {
      int n = u.hits.size();
      u.pos = (u.pos + (key == "下条" ? 1 : -1) + n) % n;
      u.page = 0;
      readPage(true);
    } else if (key == "收藏" || key == "已收藏") {
      auto it = find(saved.begin(), saved.end(), item());
      if (it == saved.end())
        saved.insert(saved.begin(), item());
      else
        saved.erase(it);
      writeLists();
    } else if (key == "朗读") {
      auto &audio = chinese.sound;
      if (!audio.busy()) {
        if (chinese.lex.readNumbered(audio, current().num))
          audio.play(false);
        else
          status = "暂无读音";
      }
    } else if (key == "笔顺") {
      for (auto cp : chars())
        if (!chinese.paths.count(cp)) {
          status = "暂无笔顺";
          return;
        }
      int id = item();
      pad.reset();
      pad.guide = true;
      pad.character = 0;
      push(Trace, "笔顺练习", {id});
    } else if (key == "组词" || key == "多音") {
      auto w = current().word;
      vector<int> result;
      for (int i = 0; i < int(rows.size()); i++) {
        auto &r = rows[i];
        if (key == "多音" ? r.word == w
                          : r.word != w && r.word.find(w) != string_view::npos)
          result.push_back(i);
      }
      if (result.empty()) {
        status = "暂无关联词";
        return;
      }
      push(Results, key, move(result));
    }
  }
  void onKey(Key key) {
    if (key == Key::B)
      act("返回");
    else if (key == Key::RIGHT)
      act("下页");
    else if (key == Key::LEFT)
      act("上页");
    else if (key == Key::Y && ui().view == Detail)
      act("朗读");
    else if (key == Key::X && ui().view == Ink)
      act("撤销");
    else if (key == Key::A) {
      if (ui().view == Home)
        act("手写查字");
      else if (ui().view == Detail)
        act("下页");
      else if (ui().view != Trace)
        details(ui().page * (ui().view == Results ? 12 : 6));
    }
  }
  void render(Canvas &t, Canvas &c);
} hanzi;
inline void HanziApp::render(Canvas &t, Canvas &c) {
  drawBase(t);
  drawBase(c);
  buttons.clear();
  auto &u = ui();
  auto accent = gLight ? gAccent.dark : gAccent.band;
  auto btn = [&](int x, int y, int w, int h, string name, bool high = false,
                 string action = "") {
    int size = min(27, h - 15);
    if (!name.empty() && (unsigned char)name.front() > 127)
      size = min(size, (w - 14) / max(1, int(wrap(name, 1).size())));
    c.box(x, y, w, h, cardStyle(high));
    label(c, name, x + w / 2, y + (h - size) / 2 - 1, size,
          high ? accent : C_INK);
    buttons.push_back({x, y, w, h, action.empty() ? name : action});
  };
  auto line = [&](string text, int y, int px, unsigned color) {
    label(t, text, 320, y, px, color);
  };
  auto shortTitle = [](string_view text, int n) {
    auto bits = wrap(text, n);
    return bits.empty() ? string() : bits[0] + (bits.size() > 1 ? "…" : "");
  };
  auto footer = [&]() {
    btn(22, 395, 186, 62, "返回");
    btn(225, 395, 186, 62, "上页");
    btn(428, 395, 186, 62, "下页", true);
  };
  t.text("BANANA / HANZI", 26, 24, 24, accent, true);
  label(t, "汉语字典", 557, 22, 24, C_INK);
  t.box(20, 65, 600, 389, sheetStyle());
  t.box(36, 82, 568, 350, cardStyle(false));
  label(c, u.title, 320, 22, 27, C_INK);
  if (u.view == Home) {
    line("字", 113, 94, accent);
    line("汉语字典", 224, 34, C_INK);
    line("查字  组词  读成语", 287, 23, C_MUTED);
    line(to_string(rows.size()) + " READINGS   /   OFFLINE", 366, 21, accent);
    string actions[] = {"手写查字", "拼音查字", "部首查字", "笔画查字",
                        "词语词典", "成语词典", "生字本",   "查字历史"};
    for (int i = 0; i < 8; i++)
      btn(23 + i % 2 * 302, 65 + i / 2 * 81, 290, 71, actions[i], i == 0);
    btn(23, 396, 592, 61, "返回");
    return;
  }
  if (u.view == Trace) {
    line(wrap(current().word, 1)[pad.character], 115, 104, accent);
    line(shortTitle(current().py, 16), 243, 25, C_INK);
    line(pad.animation                      ? "观察笔顺"
         : pad.status == "Complete!"        ? "书写完成"
         : pad.status == "Good stroke"      ? "继续下一笔"
         : pad.status == "Start at the dot" ? "从圆点开始书写"
                                            : "请按提示重试",
         296, 24, C_INK);
    line(to_string(pad.ink.size()) + " / " + to_string(paths().size()), 367, 25,
         C_MUTED);
    pad.render(c, paths(), accent);
    string actions[] = {"演示", "撤销", "清空", "换字", "返回"};
    for (int i = 0; i < 5; i++)
      btn(415, 68 + i * 78, 200, 66, actions[i], !i);
    return;
  }
  if (u.view == Detail) {
    auto &r = current();
    string heading(r.word);
    if (r.word != r.original && r.word.size() <= 15)
      heading += "  " + string(r.original);
    line(shortTitle(heading, 13), 100, r.word.size() > 12 ? 33 : 41, accent);
    line(shortTitle(r.py, 32), 153, 22, C_INK);
    if (r.kind == "字")
      line("部首 " + string(r.rad) + "    笔画 " + to_string(r.strokes), 188,
           20, C_MUTED);
    else
      line(r.kind == "成" ? "成语" : "词语", 188, 20, C_MUTED);
    t.fill(t.U(62), t.U(219), t.U(516), t.U(2), C_RULE);
    for (int k = 0; k < 6 && u.page * 6 + k < int(lines.size()); k++) {
      auto &txt = lines[u.page * 6 + k];
      int width = 0;
      vector<unsigned> cp;
      utf8Decode(txt, cp);
      for (auto ch : cp)
        width += ch < 128 ? 12 : 20;
      label(t, txt, 66 + width / 2, 228 + 26 * k, 20, C_INK);
    }
    line(status.empty() ? to_string(u.pos + 1) + " / " +
                              to_string(u.hits.size()) + "    PAGE " +
                              to_string(u.page + 1) + " / " + to_string(pages())
                        : status,
         393, 19, accent);
    string actions[] = {"上条", "朗读", "下条", "多音", "组词", "笔顺"};
    for (int i = 0; i < 6; i++)
      btn(22 + i % 3 * 201, 70 + i / 3 * 101, 190, 86, actions[i], i == 1);
    bool star = find(saved.begin(), saved.end(), item()) != saved.end();
    btn(22, 272, 592, 88, star ? "已收藏" : "收藏", star);
    footer();
    return;
  }
  if (u.view == Radicals || u.view == Counts) {
    line(u.title, 146, 41, accent);
    line(u.view == Counts ? "选择汉字总笔画数" : "按部首笔画数排列", 236, 25,
         C_INK);
    line(to_string(u.page + 1) + " / " + to_string(pages()), 352, 24, C_MUTED);
    int n = u.view == Counts ? 64 : radicals.size();
    for (int i = 0; i < 24 && i + 24 * u.page < n; i++) {
      int j = i + 24 * u.page;
      btn(22 + i % 6 * 100, 66 + i / 6 * 80, 91, 70,
          u.view == Counts ? to_string(j + 1) : radicals[j]);
    }
    footer();
    return;
  }
  if (u.view == Ink || u.view == Keys) {
    line(u.view == Ink     ? "手写候选"
         : u.query.empty() ? "输入拼音"
                           : u.query + "_",
         115, 30, accent);
    if (u.hits.empty()) {
      line(u.view == Ink     ? "在下屏田字格内写一个字"
           : u.query.empty() ? "输入拼音或带声调的拼音"
                             : "没有匹配项",
           219, 25, C_INK);
      line(u.view == Ink ? "按笔顺书写更容易识别"
                         : "shui   /   shui3   /   xue2",
           308, 22, C_MUTED);
    } else {
      int j = u.page * 6;
      auto &r = rows[u.hits[j]];
      line(shortTitle(r.word, 8), 175, 52, C_INK);
      line(shortTitle(r.py, 20), 247, 25, accent);
      line("点击下屏候选查看释义", 308, 22, C_MUTED);
      line(to_string(u.page + 1) + " / " + to_string(pages()), 368, 22,
           C_MUTED);
    }
    if (u.view == Ink) {
      pad.ink = drawing;
      pad.render(c, {}, accent);
      for (int i = 0; i < 6 && u.page * 6 + i < int(u.hits.size()); i++) {
        int j = u.page * 6 + i;
        btn(415 + 102 * (i % 2), 66 + i / 2 * 74, 96, 65,
            string(rows[u.hits[j]].word), i == 0, "#" + to_string(j));
      }
      btn(415, 291, 96, 48, "撤销");
      btn(517, 291, 96, 48, "清空");
      btn(415, 345, 198, 48, "下页");
      btn(415, 399, 198, 49, "返回");
      return;
    }
    for (int i = 0; i < 6 && u.page * 6 + i < int(u.hits.size()); i++) {
      int j = u.page * 6 + i;
      btn(21 + 201 * (i % 3), 60 + 51 * (i / 3), 192, 45,
          shortTitle(rows[u.hits[j]].word, 6), i == 0, "#" + to_string(j));
    }
    string keyboard[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
    for (int i = 0; i < 3; i++) {
      int x = 320 - 30 * int(keyboard[i].size());
      for (char ch : keyboard[i]) {
        btn(x + 3, 168 + 53 * i, 54, 47, string(1, ch));
        x += 60;
      }
    }
    for (int i = 0; i < 5; i++)
      btn(22 + i * 72, 329, 65, 52, to_string(i + 1));
    btn(382, 329, 110, 52, "删除");
    btn(501, 329, 113, 52, "清空");
    footer();
    return;
  }
  line(u.title, 145, 36, accent);
  line(u.hits.empty() ? "暂无记录" : "点击下屏条目查看释义", 236, 24, C_INK);
  line(to_string(u.hits.size()) + " ENTRIES    PAGE " + to_string(u.page + 1) +
           " / " + to_string(pages()),
       346, 21, C_MUTED);
  for (int i = 0; i < 12 && u.page * 12 + i < int(u.hits.size()); i++) {
    int j = u.page * 12 + i;
    auto &r = rows[u.hits[j]];
    string display = shortTitle(r.word, 6);
    if (r.kind == "字")
      display += " " + shortTitle(r.py, 6);
    btn(22 + 201 * (i % 3), 65 + 80 * (i / 3), 190, 70, display, false,
        "#" + to_string(j));
  }
  footer();
}
