#pragma once
#include "handwriting.h"
#include "pinyin.h"
#include "practice_audio.h"

struct Lesson {
  string word, py, english, plain, tones;
  int start, length;
  vector<uint32_t> chars;
};
struct Mandarin {
  enum Page { Cards, Write, Speak, Spell, Tones, Search };
  Page page = Cards;
  vector<Lesson> decks[7];
  int level = 0, positions[7] = {};
  map<unsigned, vector<Stroke>> paths;
  ifstream file;
  string state, entry, feedback;
  PinyinDictionary lex;
  bool direct = false, lookupWrite = false;
  Writing pad;
  PracticeAudio sound;

  vector<Zone> buttons;
  bool active = false;
  Lesson &word() { return decks[level][positions[level]]; }
  string title() { return level ? "HSK " + to_string(level) : "Daily talk"; }
  vector<uint32_t> characters() {
    vector<uint32_t> chars;
    if (lookupWrite) {
      utf8Decode(lex.item().word, chars);
      return chars;
    }
    return word().chars;
  }
  vector<Stroke> &curves() { return paths.at(characters()[pad.character]); }
  bool load(const filesystem::path &dir, bool testing) {
    if (!lex.load(dir))
      return false;
    file.open(dir / "zh.pcm", ios::binary);
    ifstream in(dir / "lessons.tsv"), p(dir / "paths.bin", ios::binary);
    if (!file || !in || !p)
      return false;
    unsigned code;
    int n;
    while (p.read((char *)&code, 4)) {
      if (!p.read((char *)&n, 4) || n < 1 || n > 128)
        return false;
      auto &list = paths[code];
      while (n--) {
        unsigned count;
        if (!p.read((char *)&count, 4) || count < 1 || count > 512)
          return false;
        int16_t data[1024];
        if (!p.read((char *)data, 4 * count))
          return false;
        Stroke curve;
        for (size_t i = 0; i < count; i++)
          curve.push_back({data[2 * i], data[2 * i + 1]});
        list.push_back(move(curve));
      }
    }
    fprintf(stderr, "Loaded %zu stroke sequences\n", paths.size());
    string line;
    while (getline(in, line)) {
      istringstream row(line);
      int group;
      Lesson r;
      if (!(row >> group) || group < 0 || group > 6)
        return false;
      row.get();
      for (auto field : {&r.word, &r.py, &r.english, &r.plain, &r.tones})
        if (!getline(row, *field, '\t'))
          return false;
      if (!(row >> r.start >> r.length) || r.length < 1 || r.length > 200000)
        return false;
      utf8Decode(r.word, r.chars);
      if (r.chars.empty() || r.tones.size() != r.chars.size())
        return false;
      for (auto ch : r.chars)
        if (!paths.count(ch))
          return false;
      decks[group].push_back(move(r));
    }
    for (auto &deck : decks)
      if (deck.empty())
        return false;
    if (!testing) {
      state = (dir / "mandarin-progress.txt").string();
      ifstream f(state);
      if (!(f >> level) || level < 0 || level > 6)
        level = 0;
      for (int i = 0; i < 7; i++)
        if (!(f >> positions[i]) || positions[i] < 0 ||
            positions[i] >= int(decks[i].size()))
          positions[i] = 0;
    }
    return true;
  }
  void select(int l, int index) {
    level = (l + 7) % 7;
    int n = decks[level].size();
    positions[level] = (index + n) % n;
    sound.clear();
    pad.character = 0;
    pad.reset();
    entry.clear();
    feedback.clear();
    sound.setModel(file, word().start, word().length);
    if (!state.empty()) {
      ofstream f(state + ".tmp");
      f << level;
      for (int i : positions)
        f << " " << i;
      f.close();
      if (f)
        rename((state + ".tmp").c_str(), state.c_str());
    }
  }
  void change(Page target) {
    sound.clear();
    pad.reset();
    pad.character = 0;
    entry.clear();
    feedback.clear();
    buttons.clear();
    if (page == Search && target == Cards)
      sound.setModel(file, word().start, word().length);
    page = target;
    if (!lookupWrite)
      lex.update("");
    lookupWrite = false;
  }
  void open(bool dictionary) {
    active = true;
    direct = dictionary;
    select(level, positions[level]);
    change(dictionary ? Search : Cards);
  }
  void action(string key) {
    if (!active)
      return;
    if (key == "Back") {
      if (lookupWrite) {
        change(Search);
        return;
      }
      if (page == Cards || (direct && page == Search))
        active = false;
      change(Cards);
      return;
    }
    if (sound.mic && key != "Record" && key != "Stop")
      return;
    if (sound.player.valid())
      return;
    if (page == Search) {
      feedback.clear();
      if (key == "Write" && !lex.hits.empty()) {
        vector<uint32_t> chars;
        utf8Decode(lex.item().word, chars);
        for (auto cp : chars)
          if (!paths.count(cp)) {
            feedback = "No stroke data";
            return;
          }
        lookupWrite = true;
        page = Write;
        pad.reset();
        pad.character = 0;
        buttons.clear();
      } else if (key == "Listen" && !lex.hits.empty()) {
        bool matched = false;
        for (auto &deck : decks)
          for (auto &w : deck)
            if (w.word == lex.item().word && w.py == lex.item().py) {
              sound.setModel(file, w.start, w.length);
              matched = true;
              break;
            }
        if (matched || lex.read(sound))
          sound.play(false);
        else
          feedback = "No recording";
      } else if ((key == "Prev" || key == "Next") && !lex.hits.empty()) {
        int n = lex.hits.size();
        lex.pos = (lex.pos + (key == "Next" ? 1 : -1) + n) % n;
        lex.page = 0;
      } else if (key == "More" && !lex.hits.empty()) {
        lex.page = (lex.page + 1) %
                   max(1, int((wrap(lex.item().en, 30).size() + 2) / 3));
      } else if (key == "Del" && !lex.query.empty())
        lex.update(lex.query.substr(0, lex.query.size() - 1));
      else if (key == "Clear")
        lex.update("");
      else if (key.size() == 1 && lex.query.size() < 24)
        lex.update(lex.query + key);
      return;
    }
    if (lookupWrite && key == "Next") {
      change(Search);
      action("Next");
      return;
    }
    if (lookupWrite &&
        (key == "Deck" || key == "Deck-" || key == "Prev" || key == "Listen"))
      return;
    if (key == "Next" || key == "Prev") {
      select(level, positions[level] + (key == "Next" ? 1 : -1));
      return;
    }
    if (key == "Deck" || key == "Deck-") {
      int l = (level + (key == "Deck" ? 1 : 6)) % 7;
      select(l, positions[l]);
      return;
    }
    if (key == "Listen") {
      sound.play(false);
      return;
    }
    if (page == Cards) {
      if (key == "Write")
        change(Write);
      if (key == "Speak")
        change(Speak);
      if (key == "Pinyin")
        change(Spell);
      if (key == "Tones")
        change(Tones);
      if (key == "Search")
        change(Search);
    } else if (page == Speak) {
      if (key == "Record" || key == "Stop")
        sound.record();
      if (key == "Replay")
        sound.play(true);
      if (key == "Compare")
        sound.play(false, true);
      if (key == "Erase")
        sound.clear();
    } else if (page == Write) {
      if (key == "Demo") {
        pad.animation = nowMs();
        pad.pen.clear();
      }
      if (key == "Undo") {
        if (!pad.ink.empty())
          pad.ink.pop_back();
        pad.status = "Try again";
        pad.animation = 0;
      }
      if (key == "Clear")
        pad.reset();
      if (key == "Guide" || key == "Hide")
        pad.guide = !pad.guide;
      if (key == "Char") {
        pad.character = (pad.character + 1) % characters().size();
        pad.reset();
      }
    } else {
      auto &target = page == Spell ? word().plain : word().tones;
      if (key == "Del") {
        if (!entry.empty())
          entry.pop_back();
        feedback.clear();
      }
      if (key.size() == 1 && entry.size() < target.size()) {
        entry += key;
        feedback.clear();
      }
      if (key == "Check") {
        feedback = entry == target ? "Correct!" : "Try again";
        if (entry != target)
          entry.clear();
        sound.play(false);
      }
    }
  }
  void onKey(Key k) {
    if (k == Key::B)
      action("Back");
    if (k == Key::Y)
      action("Listen");
    if (k == Key::LEFT)
      action("Prev");
    if (k == Key::RIGHT)
      action("Next");
    if (k == Key::L)
      action("Deck-");
    if (k == Key::R)
      action("Deck");
    if (k == Key::X)
      action(page == Write ? "Undo" : page == Cards ? "Write" : "Del");
    if (k == Key::A)
      action(page == Cards    ? "Speak"
             : page == Write  ? "Demo"
             : page == Speak  ? "Record"
             : page == Search ? "Listen"
                              : "Check");
  }
  void touch(int x, int y, bool up) {
    if (page == Write) {
      if (!up) {
        pad.point(x, y);
        return;
      }
      if (!pad.pen.empty()) {
        pad.point(x, y);
        pad.finish(curves());
        return;
      }
    }
    if (up)
      for (auto &z : buttons)
        if (x >= z.x && y >= z.y && x < z.x + z.w && y < z.y + z.h) {
          action(z.action);
          return;
        }
  }
  void render(Canvas &t, Canvas &c) {
    drawBase(t);
    drawBase(c);
    buttons.clear();
    auto accent = gLight ? gAccent.dark : gAccent.band;
    auto btn = [&](int x, int y, int w, int h, string text, bool hi = false) {
      buttons.push_back({x, y, w, h, text});
      c.box(x, y, w, h, cardStyle(hi));
      int px = min(26, (w - 14) * 3 / (2 * int(text.size())));
      c.text(text, x + w / 2, y + (h - px) / 2 - 2, px, hi ? accent : C_INK,
             true, 1, w - 10);
    };
    auto line = [&](string text, int y, int n, uint32_t color) {
      label(t, text, 320, y, n, color);
    };
    auto &r = word();
    t.text("LEARN CHINESE", 25, 24, 26, accent, true);
    if (page == Search || lookupWrite)
      t.text("PINYIN DICTIONARY", 612, 25, 22, C_INK, true, 2);
    else
      t.text(title() + "   " + to_string(positions[level] + 1) + " / " +
                 to_string(decks[level].size()),
             612, 25, 23, C_INK, true, 2);
    t.box(20, 67, 600, 389, sheetStyle());
    t.box(36, 84, 568, 350, cardStyle(false));
    const char *names[] = {"Vocabulary", "Handwriting",   "Speak & compare",
                           "Pinyin",     "Tone practice", "Find a word"};
    c.text(names[page], 320, 20, 27, C_INK, true, 1);
    if (page == Write) {
      int index = pad.character;
      auto text = lookupWrite ? lex.item().word : r.word;
      line(wrap(text, 1)[index], 106, 104, accent);
      line(wrap(lookupWrite ? lex.item().py : r.py, 16)[0], 221, 30, C_INK);
      line(wrap(lookupWrite ? lex.item().en : r.english, 26)[0], 270, 22,
           C_INK);
      line("CHAR " + to_string(index + 1) + "/" +
               to_string(characters().size()) + "     STROKES  " +
               to_string(pad.ink.size()) + " / " + to_string(curves().size()),
           323, 21, C_MUTED);
      line(pad.animation ? "Watch the stroke order" : pad.status, 373, 24,
           accent);
      pad.render(c, curves(), accent);
      string actions[] = {
          "Demo", pad.guide ? "Hide" : "Guide", "Undo", "Clear", "Char", "Next",
          "Back"};
      for (int i = 0; i < 7; i++)
        btn(414, 64 + 56 * i, 204, 49, actions[i], i == 0);
      return;
    }
    if (page == Search) {
      line(lex.query.empty() ? "Pinyin or English" : lex.query + "_", 103, 24,
           accent);
      if (lex.hits.empty()) {
        line(lex.query.empty() ? to_string(lex.entries.size()) + " ENTRIES"
                               : "No matches",
             192, 28, C_INK);
        line("shui  /  shui3  /  water", 268, 25, accent);
        line("Use v for u with two dots", 339, 21, C_MUTED);
      } else {
        auto &e = lex.item();
        auto head = e.word == e.trad ? e.word : e.word + "  " + e.trad;
        line(wrap(head, 14)[0], 147, 36, C_INK);
        line(wrap(e.py, 22)[0], 202, 23, accent);
        auto lines = wrap(e.en, 30);
        for (int i = 0; i < 3 && lex.page * 3 + i < int(lines.size()); i++)
          line(lines[lex.page * 3 + i], 248 + i * 33, 19, C_INK);
        line(feedback.empty()
                 ? to_string(lex.pos + 1) + " / " + to_string(lex.hits.size()) +
                       "   PAGE " + to_string(lex.page + 1) + "/" +
                       to_string((lines.size() + 2) / 3)
                 : feedback,
             372, 20, C_MUTED);
      }
      string keys[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
      for (int i = 0; i < 3; i++) {
        int x = 320 - int(keys[i].size()) * 30;
        for (char ch : keys[i]) {
          btn(x + 3, 58 + 56 * i, 54, 50, string(1, ch));
          x += 60;
        }
      }
      for (int i = 0; i < 5; i++)
        btn(22 + i * 75, 230, 69, 55, to_string(i + 1));
      btn(398, 230, 100, 55, "Del");
      btn(505, 230, 109, 55, "Clear");
      string options[] = {"Prev", "Next", "More", "Back", "Listen", "Write"};
      for (int i = 0; i < 6; i++)
        btn(22 + (i % 3) * 201, 296 + (i / 3) * 80, 190, 70, options[i], i > 3);
      return;
    } else {
      line(r.word, 106, min(64, 488 / int(r.chars.size())), accent);
      if (page == Spell || page == Tones) {
        line(r.english, 201, 25, C_INK);
        auto &answer = page == Spell ? r.plain : r.tones;
        line(entry + string(answer.size() - entry.size(), '_'), 260, 32,
             accent);
        line(feedback.empty() ? (page == Spell ? "No spaces. Use v for umlaut u"
                                               : "One tone per character")
                              : feedback,
             331, 22, C_INK);
        line(feedback == "Correct!" ? r.py
             : page == Spell        ? "Type the whole word"
                                    : "Use 5 for the neutral tone",
             377, 21, C_MUTED);
      } else {
        line(r.py, 184, 30, C_INK);
        if (page == Speak) {
          line(r.english, 229, 23, C_INK);
          auto graph = [&](const Contour &trace, int y, string name,
                           uint32_t col) {
            t.text(name, 58, y + 6, 18, C_MUTED, true);
            t.fill(t.U(160), t.U(y + 36), t.U(409), t.U(1), C_RULE);
            Point last{};
            for (int i = 0; i < 96; i++) {
              if (!trace[i]) {
                last = {};
                continue;
              }
              Point p{163 + i * 4,
                      y + 36 -
                          int(36 * clamp(log(trace[i] / 75.) / log(440. / 75),
                                         0., 1.))};
              segment(t, last.x ? last : p, p, 2, col);
              last = p;
            }
          };
          graph(sound.demo, 266, "MODEL", accent);
          graph(sound.user, 323, "YOU", C_INK);
          line(sound.status, 384, 21, accent);
        } else {
          auto lines = wrap(r.english, 32);
          for (int i = 0; i < min(3, int(lines.size())); i++)
            line(lines[i], 244 + 32 * i, 24, C_INK);
          line(sound.status, 375, 20, C_MUTED);
        }
      }
    }
    if (page == Cards || page == Speak) {
      vector<string> actions =
          page == Cards
              ? vector<string>{"Listen", "Speak", "Write", "Pinyin", "Tones",
                               "Search", "Prev",  "Next",  "Back",   "Deck"}
              : vector<string>{"Listen", sound.mic ? "Stop" : "Record",
                               "Replay", "Compare",
                               "Erase",  "Back",
                               "Prev",   "Next"};
      int h = page == Cards ? 79 : 90;
      for (size_t i = 0; i < actions.size(); i++)
        btn(22 + 303 * (i % 2), 62 + h * (i / 2), 292, h - 10, actions[i],
            i == 1);
      if (page == Speak) {
        if (sound.mic)
          c.fill(c.U(32), c.U(436),
                 c.U(min(575, int(sound.take.size() * 575 / 96000))), c.U(8),
                 C_RED);
        else
          c.text("6 SEC   /   LOCAL ONLY", 320, 426, 20, C_MUTED, true, 1);
      }
      return;
    }
    if (page == Tones) {
      for (int i = 0; i < 5; i++)
        btn(25 + i * 119, 97, 110, 160, to_string(i + 1));
      btn(25, 281, 586, 70, "Listen", true);
    } else {
      string rows[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"};
      for (int j = 0; j < 3; j++) {
        int x = 320 - int(rows[j].size()) * 30;
        for (char ch : rows[j]) {
          btn(x + 3, 66 + j * 78, 54, 70, string(1, ch));
          x += 60;
        }
      }
      btn(24, 303, 592, 65, "Listen");
    }
    string footer[] = {"Back", "Del", "Next", "Check"};
    for (int i = 0; i < 4; i++)
      btn(22 + i * 151, 382, 143, 72, footer[i], i == 3);
  }
} chinese;
