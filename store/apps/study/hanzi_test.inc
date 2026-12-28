{
  app.onTouch(511, 416);
  assert(hanzi.active);
  hanzi.saved.clear();
  hanzi.recent.clear();
  shot("hanzi-home");
  app.onKey(Key::A);
  auto drawWord = [&](unsigned ch) {
    int i = 0;
    hanzi.act("清空");
    for (auto &stroke : chinese.paths.at(ch)) {
      int x = 0, y = 0;
      for (auto p : stroke) {
        x = 72 + p.x * 279 / 1024 + (i * 11 % 7) - 3;
        y = 100 + p.y * 302 / 1024 + (i * 13 % 5) - 2;
        hanzi.point(x, y);
        i++;
      }
      app.onTouch(x, y);
    }
    auto &hits = hanzi.ui().hits;
    return find_if(hits.begin(), hits.end(),
                   [&](int id) {
                     vector<unsigned> v;
                     utf8Decode(string(hanzi.rows[id].word), v);
                     return v[0] == ch;
                   }) -
           hits.begin();
  };
  for (unsigned ch : {0x4eba, 0x6728, 0x5927, 0x65e5, 0x5b66, 0x6c34}) {
    auto rank = drawWord(ch);
    assert(rank < 6 && rank < int(hanzi.ui().hits.size()));
  }
  assert(hanzi.rows[hanzi.ui().hits[0]].word == "水");
  shot("hanzi-ink");
  app.onTouch(463, 94);
  assert(hanzi.current().word == "水" && hanzi.current().strokes == 4);
  shot("hanzi-water");
  hanzi.act("收藏");
  hanzi.readLists();
  assert(hanzi.saved.size() == 1);
  hanzi.act("组词");
  assert(!hanzi.ui().hits.empty());
  hanzi.back();
  hanzi.act("笔顺");
  assert(hanzi.paths().size() == 4);
  hanzi.back();
  hanzi.back();
  hanzi.back();
  hanzi.act("成语词典");
  for (char ch : string("shuidaoqucheng"))
    hanzi.act(string(1, ch));
  assert(!hanzi.ui().hits.empty());
  hanzi.details(0);
  assert(hanzi.current().word == "水到渠成");
  shot("hanzi-idiom");
  hanzi.back();
  hanzi.back();
  hanzi.act("部首查字");
  hanzi.act("水");
  assert(!hanzi.ui().hits.empty());
  shot("hanzi-radical");
  hanzi.back();
  hanzi.back();
  hanzi.act("笔画查字");
  hanzi.act("4");
  assert(!hanzi.ui().hits.empty());
  hanzi.back();
  hanzi.back();
  hanzi.act("拼音查字");
  for (char ch : string("xue2"))
    hanzi.act(string(1, ch));
  shot("hanzi-pinyin");
  assert(!hanzi.ui().hits.empty());
  hanzi.back();
  hanzi.act("生字本");
  hanzi.details(0);
  assert(hanzi.current().word == "水");
  hanzi.back();
  hanzi.back();
  hanzi.back();
  assert(!hanzi.active);
  remove(hanzi.file.c_str());
  app.render(top, bot);
}
