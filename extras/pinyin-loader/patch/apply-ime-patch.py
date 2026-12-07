#!/usr/bin/env python3
"""给 BananaOS 的 UI 打「拼音输入法」补丁：搜索框里打拼音，选候选，汉字上屏。

用法（在 BananaLinux 源码树根目录）：
    python apply-ime-patch.py /path/to/BananaLinux --dry-run    只看能不能打上，打印 diff
    python apply-ime-patch.py /path/to/BananaLinux              真打补丁
    python apply-ime-patch.py /path/to/BananaLinux --check      只检查状态（已打 / 未打 / 对不上）

做的事：
    1. 把 pinyin_ime.h 复制到 ui/src/
    2. settings.h：include、一个 PinyinIme 成员、两个方法声明
    3. settings.cpp：搜索页加载词库、字母进拼音、1-9 选候选、退格/空格/Done 的配合、
       候选行接管按钮条、输入框里显示正在打的拼音

词库不在这里生成（gen-ime-dict.py 管），补丁只要求运行时 /data/banana/ime.dict 存在；
没有这个词库时 IME 全程不介入，键盘行为与打补丁前完全一致。
"""
from __future__ import annotations

import difflib
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent


def tabs(text: str) -> str:
    """把每行开头的 4 空格缩进换成 tab（源码用 tab；这里用空格写是为了好读）。"""
    out = []
    for line in text.split("\n"):
        body = line.lstrip(" ")
        n = len(line) - len(body)
        assert n % 4 == 0, f"缩进不是 4 的倍数: {line!r}"
        out.append("\t" * (n // 4) + body)
    return "\n".join(out)


def P(old: str, new: str) -> tuple[str, str]:
    return tabs(old.lstrip("\n")), tabs(new.lstrip("\n"))


# ---------------------------------------------------------------- settings.h
H_INCLUDE = P(
    """
#include "lang.h"
""",
    """
#include "lang.h"
#include "pinyin_ime.h"
""",
)

H_MEMBER = P(
    """
        std::string pw;
""",
    """
        std::string pw;
        PinyinIme ime;    // (pinyin_ime.h: the search box's pinyin, its candidates over the chips)
""",
)

H_DECL = P(
    """
        Result keyboardKey(int row, int col);
""",
    """
        Result keyboardKey(int row, int col);
        // the search box's pinyin (pinyin_ime.h): a candidate picked, and the row of them where the chips sit
        Result imePick(int index);
        void renderImeCandidates();
        struct ImeSlot { float x, w; };    // (a candidate's place in the row: as wide as its word needs)
        std::vector<ImeSlot> imeSlots();   // (the row, measured: the same numbers the taps go through)
        int imeSlotAt(float x);
""",
)

# -------------------------------------------------------------- settings.cpp
C_OPEN = P(
    """
    void Settings::openSearch(const std::string& start)
    {
        open();
        startEntry(ENTRY_SEARCH, "Search games", "Type a name", LIST, start);
    }
""",
    """
    void Settings::openSearch(const std::string& start)
    {
        open();
        // the card's dictionary, read once (no dictionary: every branch below stands down and the keyboard is as it was)
        static bool tried = false;
        // the card's dictionary, or the one the image ships (a freshly flashed card has no /data/banana yet)
        if (!tried) { tried = true; if (!ime.load(data + "/banana/ime.dict")) ime.load("/usr/share/banana/ime.dict"); }
        ime.reset();
        startEntry(ENTRY_SEARCH, "Search games", "Type a name", LIST, start);
    }
""",
)

C_KEYS = P(
    """
        if (row < 4)
        {
            if (pw.size() < entryMax) pw += KEYS[layer][row][col];
            message.clear();
            return MOVED;
        }
""",
    """
        if (row < 4)
        {
            const char c = KEYS[layer][row][col];
            // the search box: the lower-case letters make pinyin (the candidates show where the chips sit), 1..9 pick one
            if (entry == ENTRY_SEARCH && ime.ready())
            {
                if (ime.composing())
                {
                    if (c >= '1' && c <= '9') return imePick(c - '1');
                    if (c == '0') return imePick(9);
                }
                if (layer == 0 && c >= 'a' && c <= 'z' && ime.letter(c)) { message.clear(); return MOVED; }
                // a capital (Shift) while pinyin is half typed: the word so far first, then the letter as it is
                if (layer == 1 && ime.composing())
                {
                    std::string w = ime.commitFirst();
                    if (pw.size() + w.size() <= entryMax) pw += w;
                }
            }
            if (pw.size() < entryMax) pw += c;
            message.clear();
            return MOVED;
        }
""",
)

C_FKEYS = P(
    """
        case 2: if (pw.size() < entryMax) pw += ' '; break;
        case 3: popChar(pw); break;
""",
    """
        case 2:
            if (ime.composing() && !ime.candidates().empty()) return imePick(0);    // (Space takes the first, as Y does)
            if (pw.size() < entryMax) pw += ' ';
            break;
        case 3:
            if (ime.composing()) { ime.backspace(); break; }    // (the pinyin before the field's characters)
            popChar(pw);
            break;
""",
)

C_DONE = P(
    """
        case 4: return finishEntry();
""",
    """
        case 4:
            // a word picked when Done comes before a candidate was chosen: its first, so what was typed isn't lost
            if (ime.composing())
            {
                std::string w = ime.commitFirst();
                if (pw.size() + w.size() <= entryMax) pw += w;
            }
            return finishEntry();
""",
)

C_BACK = P(
    """
        case Key::B:
            if (pw.empty() && entry == ENTRY_SEARCH) { close(); return CLOSED; }
""",
    """
        case Key::B:
            if (ime.composing()) { ime.backspace(); return MOVED; }    // (the pinyin first, then the field's characters)
            if (pw.empty() && entry == ENTRY_SEARCH) { close(); return CLOSED; }
""",
)

C_SPACE = P(
    """
        case Key::Y: if (pw.size() < entryMax) pw += ' '; return MOVED;
""",
    """
        case Key::Y:
            if (ime.composing()) return imePick(0);    // (a space takes the first candidate, as the keyboards do)
            if (pw.size() < entryMax) pw += ' ';
            return MOVED;
""",
)

C_TOUCH = P(
    """
        if (downY >= 418 && downY <= 466) return pressKeyboard(chipAt(keyboardChips(), downX));
""",
    """
        if (downY >= 418 && downY <= 466)
        {
            // while pinyin is being typed the candidates are there in the chips' place (none for what is typed: the
            // chips, so B and START still work). A tap goes to the slot it lands in, as they are drawn: not all the
            // same width, each as wide as its word
            if (ime.composing() && !ime.candidates().empty())
            {
                int i = imeSlotAt(downX);
                if (i >= 0) return imePick(i);
                return MOVED;
            }
            return pressKeyboard(chipAt(keyboardChips(), downX));
        }
""",
)

C_SHOW_TOP = P(
    """
        if (!pw.empty())\t// (what was typed, as it is)
        {
            AsNamed named(*this);
            std::string shown = fitEnd(pw, true, 22, 480);
""",
    """
        const std::string typing = pw + ime.preedit();    // (the pinyin being typed, after what is typed)
        if (!typing.empty())
        {
            AsNamed named(*this);
            std::string shown = fitEnd(typing, true, 22, 480);
""",
)

C_SHOW_PANEL = P(
    """
            if (pw.empty()) text(entrySub.empty() ? "Type here" : entrySub, true, 22, 58, 28, p.muted);
            else
            {
                AsNamed named(*this);\t// (what was typed, as it is)
                std::string t = fitEnd(pw, true, 24, room);
""",
    """
            if (typing.empty()) text(entrySub.empty() ? "Type here" : entrySub, true, 22, 58, 28, p.muted);
            else
            {
                AsNamed named(*this);\t// (what was typed, as it is)
                std::string t = fitEnd(typing, true, 24, room);
""",
)

C_CANDIDATES = P(
    """
        drawChips(keyboardChips());
        be->endScreen();
    }

    // the buttons that work anywhere on the keyboard (a tap on one presses it)
    std::vector<Settings::Chip> Settings::keyboardChips()
""",
    """
        if (ime.composing() && !ime.candidates().empty()) renderImeCandidates();
        else drawChips(keyboardChips());
        be->endScreen();
    }

    // the candidates' place in the row: as wide as each word needs, so a name is shown whole. A ninth of the row was
    // 67 px and the CJK face is drawn at the fallback's whole pixel size (16 px at 20), which held three characters and
    // cut the fourth. The last candidates give way when a row of long names can't be measured in: five kept at least
    // (fewer words shown whole beats nine cut), the rest of the row shared out even
    std::vector<Settings::ImeSlot> Settings::imeSlots()
    {
        std::vector<ImeSlot> out;
        const std::vector<std::string>& cs = ime.candidates();
        const float rowX = 18, rowW = 604, gap = 6, pad = 12, least = 34;
        int n = (int)cs.size() > 9 ? 9 : (int)cs.size();
        if (n <= 0) return out;
        std::vector<float> need(n, 0);
        float sum = 0;
        for (int i = 0; i < n; i++)
        {
            need[i] = text(cs[i], true, 20, 0, 0, Color(), false, 0, true) + pad + gap;
            if (need[i] < least + gap) need[i] = least + gap;
            sum += need[i];
        }
        while (n > 5 && sum > rowW) { n--; sum -= need[(size_t)n]; }
        need.resize((size_t)n);
        float extra = sum < rowW ? (rowW - sum) / n : 0;
        if (sum > rowW) for (float& v : need) v = rowW / n;    // (five long ones still over: even, and fit() cuts)
        float x = rowX;
        for (int i = 0; i < n; i++)
        {
            float w = need[(size_t)i] + extra;
            out.push_back(ImeSlot{ x, w - gap });
            x += w;
        }
        return out;
    }

    // a tap at x: the candidate drawn there (the slots are contiguous), -1 past the last
    int Settings::imeSlotAt(float x)
    {
        const std::vector<ImeSlot> sl = imeSlots();
        for (size_t i = 0; i < sl.size(); i++)
            if (x <= sl[i].x + sl[i].w + 3) return (int)i;
        return -1;
    }

    void Settings::renderImeCandidates()
    {
        SPal p = pal(light);
        const std::vector<std::string>& cs = ime.candidates();
        const std::vector<ImeSlot> sl = imeSlots();
        for (size_t i = 0; i < sl.size() && i < cs.size(); i++)
        {
            float x = sl[i].x, w = sl[i].w;
            box("slot", false, x, 418, w, 48);
            std::string shown = fit(cs[i], true, 20, w - 8);
            float tw = text(shown, true, 20, 0, 0, p.ink, false, 0, true);
            text(shown, true, 20, x + std::round((w - tw) / 2), 432, p.ink);
            text(std::to_string(i + 1), true, 13, x + 4, 421, p.muted);
        }
    }

    // a candidate picked: its word goes into the field, the pinyin is done with
    Settings::Result Settings::imePick(int index)
    {
        std::string w = ime.commit(index);
        if (!w.empty() && pw.size() + w.size() <= entryMax) pw += w;
        message.clear();
        return MOVED;
    }

    // the buttons that work anywhere on the keyboard (a tap on one presses it)
    std::vector<Settings::Chip> Settings::keyboardChips()
""",
)

PATCHES = [
    ("settings.h", "include", H_INCLUDE),
    ("settings.h", "member", H_MEMBER),
    ("settings.h", "declarations", H_DECL),
    ("settings.cpp", "openSearch: load the dictionary", C_OPEN),
    ("settings.cpp", "keyboardKey: letters make pinyin", C_KEYS),
    ("settings.cpp", "keyboardKey: Space and Del follow the pinyin", C_FKEYS),
    ("settings.cpp", "keyboardKey: Done commits", C_DONE),
    ("settings.cpp", "pressKeyboard: B backspaces the pinyin", C_BACK),
    ("settings.cpp", "pressKeyboard: Y takes the first candidate", C_SPACE),
    ("settings.cpp", "touchKeyboard: a tap picks a candidate", C_TOUCH),
    ("settings.cpp", "renderKeyboard: show the pinyin being typed", C_SHOW_TOP),
    ("settings.cpp", "renderKeyboard: same in the panel", C_SHOW_PANEL),
    ("settings.cpp", "renderKeyboard: the candidates row", C_CANDIDATES),
]


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    dry = "--dry-run" in sys.argv
    check = "--check" in sys.argv
    if not args:
        print(__doc__)
        return 2
    repo = Path(args[0]).resolve()
    src = repo / "ui" / "src"
    if not (src / "settings.cpp").is_file():
        print(f"[错误] {src} 下没有 settings.cpp，路径给的是 BananaLinux 源码根目录吗？")
        return 2
    header = HERE / "pinyin_ime.h"
    if not header.is_file():
        print(f"[错误] 缺 {header}")
        return 2

    text: dict[str, str] = {}
    for f in ("settings.h", "settings.cpp"):
        text[f] = (src / f).read_text(encoding="utf-8")
    original_text = dict(text)

    applied = "pinyin_ime.h" in text["settings.h"]
    if check:
        print("已打补丁" if applied else "未打补丁")
        return 0

    if not applied:
        for fname, label, (old, new) in PATCHES:
            body = text[fname]
            if new in body and old not in body:
                print(f"[跳过] {fname}: {label} 已是补丁后的样子")
                continue
            n = body.count(old)
            if n != 1:
                print(f"[失败] {fname}: {label} 的锚点出现 {n} 次（应为 1 次）")
                print("        锚点：" + repr(old.splitlines()[0][:70]))
                return 1
            text[fname] = body.replace(old, new)
        for name in text:
            new_text = text[name]
            if not dry:
                shutil.copyfile(src / name, src / (name + ".ime-orig"))
                (src / name).write_text(new_text, encoding="utf-8", newline="\n")
        if not dry:
            shutil.copyfile(header, src / header.name)
            print(f"已复制 {header.name} → {src / header.name}")

    # 打印每一处改动
    for name in ("settings.h", "settings.cpp"):
        diff = list(difflib.unified_diff(original_text[name].splitlines(), text[name].splitlines(),
                                         fromfile=f"a/ui/src/{name}", tofile=f"b/ui/src/{name}", lineterm="", n=2))
        if diff:
            print("\n".join(diff))
            print()
    (HERE / "ime-patch.diff").write_text(
        "".join(
            "\n".join(difflib.unified_diff(
                original_text[n].splitlines(), text[n].splitlines(),
                fromfile=f"a/ui/src/{n}", tofile=f"b/ui/src/{n}", lineterm="", n=3)) + "\n"
            for n in ("settings.h", "settings.cpp")
        ),
        encoding="utf-8",
    )
    print("diff 已存到 ime-patch.diff")
    if dry:
        print("\n干跑：没有写入任何文件。")
    else:
        print("\n补丁已打上。原文件备份为 settings.h.ime-orig / settings.cpp.ime-orig。")
        print("下一步：把 ime.dict 放到卡片 banana/ime.dict，然后 make ui 验证、make rgds-plus 出镜像。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
