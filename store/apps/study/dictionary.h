#pragma once
#include "platform.h"
#include <array>
#include <string_view>
struct Record {
  std::string_view key, word, ipa, meaning;
};
struct Dictionary {
  std::string data;
  std::vector<Record> entries;
  std::array<std::vector<int>, 9> decks;
  std::map<unsigned, std::array<unsigned char, 1024>> glyphs;
  bool load() {
    std::ifstream f("dictionary.tsv", std::ios::binary | std::ios::ate);
    if (!f || f.tellg() <= 0)
      return false;
    data.resize(f.tellg());
    f.seekg(0);
    if (!f.read(data.data(), data.size()))
      return false;
    std::string_view rest(data);
    entries.reserve(780000);
    while (!rest.empty()) {
      auto end = rest.find('\n');
      if (end == rest.npos)
        return false;
      auto row = rest.substr(0, end);
      rest.remove_prefix(end + 1);
      Record r;
      for (auto field : {&r.key, &r.word, &r.ipa, &r.meaning}) {
        auto p = row.find('\t');
        if (p == row.npos)
          return false;
        *field = row.substr(0, p);
        row.remove_prefix(p + 1);
      }
      int mask = atoi(row.data());
      for (int i = 0; i < 9; i++)
        if (mask & (1 << i))
          decks[i].push_back(entries.size());
      entries.push_back(r);
    }
    for (auto &d : decks)
      if (d.empty())
        return false;
    std::ifstream g("glyphs.bin", std::ios::binary);
    unsigned cp;
    while (g.read((char *)&cp, 4)) {
      int w = g.get(), h = g.get();
      if (w < 0 || h < 0 || w > 32 || h > 32)
        return false;
      auto &dst = glyphs[cp];
      for (int y = 0; y < h; y++)
        if (!g.read((char *)dst.data() + ((32 - h) / 2 + y) * 32 + (32 - w) / 2,
                    w))
          return false;
    }
    return glyphs.count('?') && glyphs.count(0x9999);
  }
  std::pair<int, int> find(const std::string &s) const {
    auto lower = [&](std::string_view k) {
      return int(std::lower_bound(entries.begin(), entries.end(), k,
                                  [](const Record &r, std::string_view key) {
                                    return r.key < key;
                                  }) -
                 entries.begin());
    };
    return {lower(s), lower(s + "{")};
  }
} dict;
