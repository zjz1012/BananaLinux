#pragma once
#include "practice_audio.h"
struct CEntry {
  string word, trad, py, num, en, plain, english;
  bool proper;
};
struct PinyinDictionary {
  vector<CEntry> entries;
  string query;
  vector<int> hits;
  int pos = 0, page = 0;
  map<string, pair<int, int>> sounds;
  ifstream syllables;
  bool load(const filesystem::path &dir) {
    syllables.open(dir / "tones.pcm", ios::binary);
    string name;
    int len;
    while (syllables >> name >> len) {
      syllables.get();
      sounds[name] = {int(syllables.tellg()), len};
      syllables.seekg(len, ios::cur);
    }
    if (sounds.size() < 1000)
      return false;
    ifstream in(dir / "cedict.tsv");
    string line;
    entries.reserve(126000);
    while (getline(in, line)) {
      string_view row(line);
      CEntry e;
      for (auto field : {&e.word, &e.trad, &e.py, &e.num, &e.en}) {
        auto i = row.find('\t');
        if (i == row.npos)
          return false;
        *field = row.substr(0, i);
        row.remove_prefix(i + 1);
      }
      e.proper = row == "1";
      for (char ch : e.num)
        if (ch >= 'a' && ch <= 'z')
          e.plain += ch;
      e.english = lowerStr(e.en);
      entries.push_back(move(e));
    }
    fprintf(stderr, "Loaded %zu entries and %zu syllables\n", entries.size(),
            sounds.size());
    return entries.size() > 120000;
  }
  void update(string s) {
    query = s;
    pos = page = 0;
    hits.clear();
    if (query.empty())
      return;
    // Stable buckets keep common words ahead of names and prefix matches.
    array<vector<int>, 7> groups;
    bool numbered = query.find_first_of("12345") != string::npos;
    for (size_t i = 0; i < entries.size(); i++) {
      auto &e = entries[i];
      auto &key = numbered ? e.num : e.plain;
      int rank = key == query         ? int(e.proper)
                 : e.english == query ? 2
                 : e.english.compare(0, query.size(), query) == 0 &&
                         e.english[query.size()] == ';'
                     ? 3
                 : key.compare(0, query.size(), query) == 0 ? 4
                 : !numbered && e.english.compare(0, query.size(), query) == 0
                     ? 5
                 : !numbered && query.size() >= 3 &&
                         e.english.find(query) != string::npos
                     ? 6
                     : -1;
      if (rank >= 0)
        groups[rank].push_back(i);
    }
    for (auto &g : groups)
      hits.insert(hits.end(), g.begin(), g.end());
  }
  CEntry &item() { return entries[hits[pos]]; }
  bool read(PracticeAudio &out) { return readNumbered(out, item().num); }
  bool readNumbered(PracticeAudio &out, string_view numeric) {
    out.model.clear();
    string name;
    for (char ch : numeric) {
      name += ch;
      if (ch < '1' || ch > '5')
        continue;
      if (!sounds.count(name))
        return false;
      auto [offset, n] = sounds[name];
      syllables.clear();
      syllables.seekg(offset);
      vector<int8_t> buf(n);
      if (!syllables.read((char *)buf.data(), n))
        return false;
      for (int sample : buf)
        out.model.push_back(decodeVoice(sample));
      name.clear();
    }
    return name.empty() && !out.model.empty();
  }
};
