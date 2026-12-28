{
  chinese.level = 0;
  chinese.positions[0] = 0;
  chinese.positions[1] = 0;
  app.onTouch(150, 414);
  assert(chinese.active);
  shot("zh-cards");
  auto &speech = chinese.sound;
  auto waitAudio = [&] {
    while (speech.player.valid()) {
      speech.tick();
      this_thread::sleep_for(chrono::milliseconds(10));
    }
    assert(speech.status == "Playback complete");
  };
  assert(!speech.model.empty());
  cst_wave *wav = new_wave();
  cst_wave_resize(wav, speech.model.size(), 1);
  wav->sample_rate = 11025;
  copy(speech.model.begin(), speech.model.end(), wav->samples);
  cst_wave_save_riff(wav, "nihao.wav");
  delete_wave(wav);
  app.onKey(Key::A);
  assert(chinese.page == Mandarin::Speak);
  shot("zh-speak");
  app.onKey(Key::Y);
  waitAudio();
  // ALSA null capture cannot provide a real utterance. Exercise the input
  // lifecycle, then explicitly inject a known contour for comparison tests.
  speech.record();
  assert(speech.mic);
  speech.tick();
  speech.finish(true);
  for (int i = 0; i < 16000; i++)
    speech.take.push_back(11000 *
                          sin(6.2831853 * (130 + i * .004) * i / 16000));
  speech.finish();
  assert(speech.user[40] > 100);
  chinese.action("Compare");
  waitAudio();
  app.onKey(Key::B);
  assert(speech.take.empty());
  chinese.action("Deck");
  assert(chinese.word().word == "水");
  chinese.action("Write");
  shot("zh-guide");
  auto &curves = chinese.curves();
  auto first = curves.front();
  reverse(first.begin(), first.end());
  assert(!checkStroke(curves.front(), first).empty());
  for (auto &curve : curves) {
    for (auto p : curve)
      chinese.touch(23 + p.x * 372 / 1024, 70 + p.y * 372 / 1024, false);
    auto p = curve.back();
    chinese.touch(23 + p.x * 372 / 1024, 70 + p.y * 372 / 1024, true);
  }
  assert(chinese.pad.ink.size() == curves.size());
  shot("zh-written");
  chinese.action("Undo");
  assert(chinese.pad.ink.size() == 3);
  chinese.action("Clear");
  assert(chinese.pad.ink.empty());
  chinese.action("Demo");
  assert(chinese.pad.animation);
  app.onKey(Key::B);
  chinese.action("Tones");
  chinese.action("3");
  chinese.action("Check");
  waitAudio();
  assert(chinese.feedback == "Correct!");
  shot("zh-tone");
  app.onKey(Key::B);
  chinese.action("Pinyin");
  for (char ch : string("shui"))
    chinese.action(string(1, ch));
  chinese.action("Check");
  waitAudio();
  assert(chinese.feedback == "Correct!");
  app.onKey(Key::B);
  app.onKey(Key::B);
  app.onKey(Key::Y);
  assert(chinese.page == Mandarin::Search);
  for (auto text : {"shui", "shui3", "water", "ping2guo3"}) {
    chinese.lex.update(text);
    assert(!chinese.lex.hits.empty());
  }
  assert(chinese.lex.item().word == "苹果");
  shot("pinyin");
  assert(chinese.lex.read(speech));
  chinese.action("Listen");
  waitAudio();
  chinese.action("Write");
  assert(chinese.lookupWrite);
  shot("pinyin-write");
  app.onKey(Key::B);
  assert(chinese.lex.item().word == "苹果");
  app.onKey(Key::B);
  assert(!chinese.active);
  app.render(top, bot);
}
