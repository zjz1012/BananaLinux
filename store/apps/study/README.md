# BananaOS 学习中心
解压后将 store 目录合并到数据分区的 store，保留已有文件。首次安装时把 systems.conf.example 追加到数据分区 banana/systems.conf 一次，确保 banana-study 有执行权限，重启后从学习中心进入。升级请保留应用目录里的 progress.txt。

- 英汉查词使用离线 ECDICT，按英文前缀检索。短语省略空格和标点输入，左右切换匹配项，释义或 A 切换长释义页。
- 单词复习点换词库或按 L/R 切换基础、中考、高考、四级、六级、考研、雅思、托福、GRE。左右换词、A 翻面。每套词库记住上次位置，按英文排序。考试标签来自 ECDICT，学习卡选取 3 至 20 个字母的单词。
- 选拼写或按 Start，点一字母或二字母切换提示长度，只输入剩余字母。X 删除，A 确认。正确时自动朗读并进入下一词，错误时保留提示重试。B 返回卡片。
- 查词、复习、拼写、打字均可点发音或按 Y，使用内置 Flite 美式英语 SLT 合成语音，经系统 ALSA 播放。合成读音可能与音标不同。打字使用当前词库，口算支持加减乘。计分按本轮提交次数统计。
- 词典及字形文件必须与程序放在一起。使用 GitHub Actions 的 Study ARM64 工作流或在 Ubuntu 安装工作流所列依赖运行 sh build.sh。构建时联网取得固定版本资源，运行时无需联网。平台层来自同仓库 Randomizer，中文为 Noto Sans CJK SC。ECDICT、Flite 和字体许可见随包文件。

## Learn Chinese / 中文学习
On the home screen tap **Learn Chinese** (X). Use Deck or L/R to switch between 16 everyday phrases and six HSK 2.0 decks. These contain 4,990 study entries with usable pronunciation and stroke data, not the complete exam lists. Each deck remembers its position in mandarin-progress.txt. Keep that file and progress.txt when updating.

- **Listen / Y** plays an offline Mandarin model. **Speak / A** opens speaking practice. Tap Record to start and Stop to finish (6 seconds maximum). Replay plays your take, Compare plays the example then your take. The two graphs show estimated pitch over relative time. They do not grade pronunciation. Erase, changing lessons or leaving the speaking screen discards the recording. Audio stays in RAM. If capture fails, check microphone support; BANANA_STUDY_MIC can select an ALSA capture device.
- **Write / X** opens the tracing grid. Demo animates stroke order. Draw one stroke from the highlighted dot, then lift the pen. Hide toggles guides, Undo removes one accepted stroke, Char cycles through characters. Matching checks direction, length and path against centerlines, not calligraphy quality.
- **Pinyin** accepts letters without tones or spaces. Type v for ü. **Tones** expects one digit per character, with 5 for a neutral tone. The quiz uses written tones. Spoken tones can change in context.
- **Pinyin / 拼音字典** on the home screen (Y) opens the independent offline CC-CEDICT index. Try shui, shui3, water, or ping2guo3. Prev/Next cycle results, More cycles definitions. Listen uses recorded synthetic phrases when matched, otherwise individual synthesized syllables when available. Write requires stroke data for every character. Simplified Chinese comes before traditional Chinese. The dictionary gives English glosses.
- Build the Mandarin resources with sh make-zh.sh and sh tone.sh in a Python 3.12 environment before sh build.sh, or use the cached Study ARM64 workflow. Copy the full store directory when upgrading. The speech pack, stroke paths and lookup tables are required alongside the executable.

## 汉语字典
首页按 L 或点汉语字典进入。手写时按笔顺逐笔写字，每次抬笔更新右侧候选，点候选查看释义。支持拼音（shui、shui3）、部首、总笔画、词语和成语检索。翻页看释义和例句，点多音、组词或笔顺继续学习。语音使用拼音音节合成，可能和连读不同。

释义、书证和例词保留《重編國語辭典修訂本》的繁体原文。简体检索别名及部首、笔画按 Unicode 数据生成，和部分纸质字典的归部、读音可能不同。成语分类为与 CC-CEDICT 标签相符的条目。无对应释义的手写字形单独提示。生字本和最近 60 条查字记录仅保存在应用目录的 hanzi-notebook.txt，升级请保留。离线手写通过笔顺和轨迹匹配，连笔、大幅改变笔顺会影响候选。
