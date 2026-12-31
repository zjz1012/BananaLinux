// BananaOS lower-screen in-game pause menu for DSCore (LD_PRELOAD bridge).
// Hooks rgds_present_canvas() and watches RGDS_CONTROL_FILE.game-menu (created
// when the user presses Menu/Home in DSCore). Holds emulation via .blocked and
// triggers instant redraws by bumping the sequence word in RGDS_OVERLAY_FILE.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <fstream>
#include <linux/input.h>
#include <mutex>
#include <poll.h>
#include <signal.h>
#include <string>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include <ft2build.h>
#include FT_FREETYPE_H

namespace {

constexpr int kScales[] = { 1, 2, 25, 3, 4 };
constexpr const char* kScaleNames[] = { "1x", "2x", "2.5x", "3x", "4x" };
constexpr int kFilter2dVals[] = { 0, 1, 2, 3, 4, 5 };
constexpr const char* kFilter2dNames[] = { "关 (原生)", "锐利", "平滑", "清晰 (Crisp)", "高清 (HD)", "柔和高清 (HD soft)" };

struct MenuFont {
    FT_Library lib = nullptr;
    FT_Face face = nullptr;
    bool loaded = false;

    void ensure() {
        if (loaded) return;
        loaded = true;
        if (FT_Init_FreeType(&lib) != 0) return;
        const char* paths[] = {
            "/usr/share/banana/rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf",
            "/usr/share/banana/rnds/fonts/PixelifySans-Medium.ttf",
        };
        for (const char* p : paths) {
            if (FT_New_Face(lib, p, 0, &face) == 0) return;
        }
    }

    static uint32_t nextUtf8(const char*& p) {
        uint8_t c = (uint8_t)*p++;
        if (c < 0x80) return c;
        if ((c & 0xE0) == 0xC0) { uint32_t r = (c & 0x1F) << 6; r |= (*p++ & 0x3F); return r; }
        if ((c & 0xF0) == 0xE0) { uint32_t r = (c & 0x0F) << 12; r |= ((*p++ & 0x3F) << 6); r |= (*p++ & 0x3F); return r; }
        uint32_t r = (c & 0x07) << 18; r |= ((*p++ & 0x3F) << 12); r |= ((*p++ & 0x3F) << 6); r |= (*p++ & 0x3F); return r;
    }

    int measure(const std::string& s, int sz) {
        if (!face) return 0;
        FT_Set_Pixel_Sizes(face, 0, sz);
        int w = 0;
        const char* p = s.c_str();
        while (*p) {
            if (FT_Load_Char(face, nextUtf8(p), FT_LOAD_DEFAULT) == 0)
                w += face->glyph->advance.x >> 6;
        }
        return w;
    }

    void draw(uint32_t* px, int W, int H, int pitch, const std::string& s, int x, int y, int sz, uint32_t col, int align = 0) {
        if (!face) return;
        FT_Set_Pixel_Sizes(face, 0, sz);
        int w = measure(s, sz);
        if (align == 1) x -= w / 2;
        else if (align == 2) x -= w;
        int penX = x, baseY = y + sz;
        const char* p = s.c_str();
        while (*p) {
            if (FT_Load_Char(face, nextUtf8(p), FT_LOAD_RENDER) == 0) {
                auto& bm = face->glyph->bitmap;
                int gx = penX + face->glyph->bitmap_left;
                int gy = baseY - face->glyph->bitmap_top;
                for (unsigned r = 0; r < bm.rows; ++r) {
                    int dy = gy + (int)r;
                    if (dy < 0 || dy >= H) continue;
                    for (unsigned c = 0; c < bm.width; ++c) {
                        int dx = gx + (int)c;
                        if (dx < 0 || dx >= W) continue;
                        uint8_t a = bm.buffer[r * bm.pitch + c];
                        if (!a) continue;
                        uint32_t& dst = px[dy * pitch + dx];
                        if (a == 255) { dst = 0xFF000000u | col; continue; }
                        uint32_t sr = (col >> 16) & 255, sg = (col >> 8) & 255, sb = col & 255;
                        uint32_t dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
                        uint32_t ia = 255 - a;
                        dst = 0xFF000000u | (((sr * a + dr * ia) / 255) << 16)
                            | (((sg * a + dg * ia) / 255) << 8)
                            | ((sb * a + db * ia) / 255);
                    }
                }
                penX += face->glyph->advance.x >> 6;
            }
        }
    }
};

inline void fillRect(uint32_t* px, int W, int H, int pitch, int x, int y, int rw, int rh, uint32_t col, uint8_t a = 255) {
    int y0 = std::max(0, y), y1 = std::min(H, y + rh);
    int x0 = std::max(0, x), x1 = std::min(W, x + rw);
    uint32_t sr = (col >> 16) & 255, sg = (col >> 8) & 255, sb = col & 255;
    uint32_t ia = 255 - a;
    for (int j = y0; j < y1; ++j) {
        uint32_t* row = px + j * pitch;
        for (int i = x0; i < x1; ++i) {
            if (a == 255) { row[i] = 0xFF000000u | col; continue; }
            uint32_t dst = row[i];
            uint32_t dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
            row[i] = 0xFF000000u | (((sr * a + dr * ia) / 255) << 16)
                   | (((sg * a + dg * ia) / 255) << 8)
                   | ((sb * a + db * ia) / 255);
        }
    }
}

inline void strokeRect(uint32_t* px, int W, int H, int pitch, int x, int y, int rw, int rh, int t, uint32_t col) {
    fillRect(px, W, H, pitch, x, y, rw, t, col);
    fillRect(px, W, H, pitch, x, y + rh - t, rw, t, col);
    fillRect(px, W, H, pitch, x, y, t, rh, col);
    fillRect(px, W, H, pitch, x + rw - t, y, t, rh, col);
}

struct BridgeState {
    std::mutex mu;
    std::atomic<bool> open{false};
    std::atomic<bool> stop{false};
    int sel = 0;
    int scaleIdx = 4;     // index in kScales
    int smooth = 1;
    int filter2dIdx = 0;  // index in kFilter2dVals
    int adaptive = 1;
    std::string ctrlBase;
    std::string overlayPath;
    uint32_t seq = 1;
    MenuFont font;
    std::thread worker;

    void bumpOverlay() {
        if (overlayPath.empty()) return;
        uint32_t hdr[4] = { 0x53444752u, 0, 0, ++seq };
        int fd = ::open(overlayPath.c_str(), O_WRONLY | O_CREAT | O_CLOEXEC, 0644);
        if (fd >= 0) {
            (void)::pwrite(fd, hdr, sizeof(hdr), 0);
            ::close(fd);
        }
    }

    void setBlocked(bool on) {
        if (ctrlBase.empty()) return;
        std::string p = ctrlBase + ".blocked";
        if (on) {
            int fd = ::open(p.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
            if (fd >= 0) ::close(fd);
        } else {
            ::unlink(p.c_str());
        }
    }

    void applyGraphicsLive() {
        using SetGfx = int (*)(int, int, int);
        static SetGfx fn = reinterpret_cast<SetGfx>(::dlsym(RTLD_DEFAULT, "rgds_set_graphics"));
        if (fn) fn(kScales[scaleIdx], smooth, 0);
    }

    void applyFilter2dLive() {
        using SetF2d = int (*)(int);
        static SetF2d fn = reinterpret_cast<SetF2d>(::dlsym(RTLD_DEFAULT, "rgds_set_filter2d"));
        if (fn) fn(kFilter2dVals[filter2dIdx]);
    }

    void applyAdaptiveLive() {
        using SetAd = int (*)(int);
        static SetAd fn = reinterpret_cast<SetAd>(::dlsym(RTLD_DEFAULT, "rgds_set_adaptive"));
        if (fn) fn(adaptive);
    }

    void showMenu() {
        std::lock_guard<std::mutex> lk(mu);
        sel = 0;
        setBlocked(true);
        open.store(true);
        bumpOverlay();
    }

    void hideMenu() {
        open.store(false);
        setBlocked(false);
        bumpOverlay();
    }

    void runLoop() {
        std::string reqPath = ctrlBase + ".game-menu";
        // Back is BTN_Z on a separate adc-keys device, outside SDL's gamepad.
        // Keep a non-grabbing reader alive during gameplay as well as in the menu.
        while (!stop.load()) {
            bool haveBack = false;
            std::vector<pollfd> fds;
#ifdef DSCORE_MENU_TEST
            constexpr const char* inputDir = "inputs";
#else
            constexpr const char* inputDir = "/dev/input";
#endif
            if (DIR* d = ::opendir(inputDir)) {
                while (dirent* e = ::readdir(d)) {
                    if (std::strncmp(e->d_name, "event", 5) == 0) {
                        std::string p = std::string(inputDir) + "/" + e->d_name;
                        int fd = ::open(p.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
                        if (fd < 0) continue;
                        unsigned char keys[KEY_MAX / 8 + 1] = {};
                        auto has = [&](int k) { return keys[k / 8] & (1u << (k % 8)); };
                        if (::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) >= 0 &&
                            (has(BTN_Z) || has(BTN_MODE) || has(BTN_SOUTH) || has(KEY_ENTER) || has(KEY_HOME))) {
                            haveBack |= has(BTN_Z);
                            fds.push_back({ fd, POLLIN, 0 });
                        } else
                            ::close(fd);
                    }
                }
                ::closedir(d);
            }

            int backFd = -1;
            int ticks = 0;
            bool rescan = false;
            while (!stop.load() && !rescan) {
                if (::unlink(reqPath.c_str()) == 0 && !open.load()) {
                    backFd = -1;
                    showMenu();
                }
                int n = ::poll(fds.data(), fds.size(), 25);
                if (!haveBack && ++ticks >= 40) break;
                if (n <= 0) continue;
                for (auto& pf : fds) {
                    if (pf.revents & (POLLHUP | POLLERR | POLLNVAL)) {
                        rescan = true;
                        break;
                    }
                    if (!(pf.revents & POLLIN)) continue;
                    input_event ev;
                    while (::read(pf.fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                        if (ev.type != EV_KEY || ev.value == 2) continue;
                        if (ev.code == BTN_Z) {
                            if (ev.value == 1) backFd = pf.fd;
                            else if (ev.value == 0 && backFd == pf.fd) {
                                backFd = -1;
                                if (open.load()) hideMenu();
                                else showMenu();
                            }
                            continue;
                        }
                        if (ev.value != 1) continue;
                        backFd = -1; // Back + another button is not a tap.
                        if (!open.load()) continue;
                        bool changed = false;
                        bool doQuit = false;
                        bool doClose = false;
                        int liveCall = 0; // 1=gfx, 2=f2d, 3=adapt
                        {
                            std::lock_guard<std::mutex> lk(mu);
                            constexpr int kRows = 6;
                            if (ev.code == KEY_UP || ev.code == BTN_DPAD_UP) {
                                sel = (sel + kRows - 1) % kRows;
                                changed = true;
                            } else if (ev.code == KEY_DOWN || ev.code == BTN_DPAD_DOWN) {
                                sel = (sel + 1) % kRows;
                                changed = true;
                            } else if (ev.code == KEY_LEFT || ev.code == BTN_DPAD_LEFT || ev.code == KEY_RIGHT || ev.code == BTN_DPAD_RIGHT) {
                                int dir = (ev.code == KEY_LEFT || ev.code == BTN_DPAD_LEFT) ? -1 : 1;
                                if (sel == 1) { scaleIdx = (scaleIdx + dir + 5) % 5; liveCall = 1; changed = true; }
                                else if (sel == 2) { smooth = !smooth; liveCall = 1; changed = true; }
                                else if (sel == 3) { filter2dIdx = (filter2dIdx + dir + 6) % 6; liveCall = 2; changed = true; }
                                else if (sel == 4) { adaptive = !adaptive; liveCall = 3; changed = true; }
                            } else if (ev.code == BTN_EAST || ev.code == KEY_ENTER) {
                                if (sel == 0) doClose = true;
                                else if (sel == 1) { scaleIdx = (scaleIdx + 1) % 5; liveCall = 1; changed = true; }
                                else if (sel == 2) { smooth = !smooth; liveCall = 1; changed = true; }
                                else if (sel == 3) { filter2dIdx = (filter2dIdx + 1) % 6; liveCall = 2; changed = true; }
                                else if (sel == 4) { adaptive = !adaptive; liveCall = 3; changed = true; }
                                else if (sel == 5) doQuit = true;
                            } else if (ev.code == BTN_SOUTH || ev.code == KEY_ESC || ev.code == BTN_MODE || ev.code == KEY_HOME) {
                                doClose = true;
                            }
                        }
                        if (liveCall == 1) applyGraphicsLive();
                        else if (liveCall == 2) applyFilter2dLive();
                        else if (liveCall == 3) applyAdaptiveLive();
                        if (doQuit) {
                            open.store(false);
                            setBlocked(false);
                            ::kill(::getpid(), SIGTERM);
                            break;
                        }
                        if (doClose) {
                            hideMenu();
                            break;
                        }
                        if (changed) bumpOverlay();
                    }
                }
            }
            for (auto& pf : fds) ::close(pf.fd);
        }
    }

    void init() {
        const char* c = std::getenv("RGDS_CONTROL_FILE");
        if (c && *c) ctrlBase = c;
        const char* o = std::getenv("RGDS_OVERLAY_FILE");
        if (o && *o) overlayPath = o;
        if (const char* s = std::getenv("DSCORE_MENU_SCALE")) {
            int v = std::atoi(s);
            for (int i = 0; i < 5; ++i) if (kScales[i] == v) scaleIdx = i;
        }
        if (const char* s = std::getenv("DSCORE_MENU_SMOOTH")) smooth = std::atoi(s) != 0 ? 1 : 0;
        if (const char* s = std::getenv("DSCORE_MENU_FILTER2D")) {
            int v = std::atoi(s);
            for (int i = 0; i < 6; ++i) if (kFilter2dVals[i] == v) filter2dIdx = i;
        }
        if (const char* s = std::getenv("DSCORE_MENU_ADAPTIVE")) adaptive = std::atoi(s) != 0 ? 1 : 0;
        if (!ctrlBase.empty()) {
            bumpOverlay();
            worker = std::thread([this] { runLoop(); });
        }
    }

    ~BridgeState() {
        stop.store(true);
        if (worker.joinable()) worker.join();
    }
};

BridgeState& state() {
    static BridgeState s;
    static std::once_flag once;
    std::call_once(once, [&] { s.init(); });
    return s;
}

// Direct KMS has no GLSL pass. Match the bundled 4xlcd-subpixel masks
// on the final panel canvas, before drawing any menu text.
struct LcdMask {
    bool enabled = false;
    uint32_t lut[10][3][256]{};
    LcdMask() {
        const char* name = std::getenv("DSCORE_LCD_MASK");
        if (!name) return;
        const bool warm = std::string(name) == "4xlcd-subpixel-warm";
        if (!warm && std::string(name) != "4xlcd-subpixel-original") return;
        enabled = true;
        const double gains[] = {1., warm ? .96 : 1., warm ? .80 : 1.};
        for (int m = 0; m < 10; ++m) for (int c = 0; c < 3; ++c) {
            double v = m % 4 == 3 ? .45 : (m % 4 == c ? 1. : .72);
            if (m >= 4) v *= .55;
            if (m >= 8) v = m == 8 ? 1. : .75;
            for (int k = 0; k < 256; ++k)
                lut[m][c][k] = uint32_t(std::min(255., k * v * gains[c] * 1.08 + .5)) << (16 - c * 8);
        }
    }
    void apply(uint32_t* px, int w, int h, int pitch) const {
        if (!enabled || !px || pitch < w ||
            !((w == 1024 && h == 768) || (w == 640 && h == 480))) return;
        for (int y = 0; y < h; ++y, px += pitch) {
            for (int x = 0; x < w; ++x) {
                // At 2.5x the rounded three-cell grid repeats every five pixels.
                int m = w == 1024 ? (x % 4 + (y % 4 == 3 ? 4 : 0))
                                  : (x % 5 == 4 || y % 5 == 4 ? 9 : 8);
                const auto& t = lut[m];
                uint32_t p = px[x];
                px[x] = (p & 0xff000000u) | t[0][(p >> 16) & 255] |
                        t[1][(p >> 8) & 255] | t[2][p & 255];
            }
        }
    }
};

} // namespace

extern "C" __attribute__((visibility("default")))
void rgds_present_canvas(int display, uint32_t* px, int w, int h, int pitch) {
    static const LcdMask mask;
    mask.apply(px, w, h, pitch);
    BridgeState& st = state();
    if (!st.open.load(std::memory_order_relaxed)) return;
    if (display != 0 || !px || w <= 0 || h <= 0) return;

    std::lock_guard<std::mutex> lk(st.mu);
    st.font.ensure();

    // Scale coordinates cleanly for both 640x480 (RG DS) and 1024x768 (RG DS Plus)
    auto sx = [w](int v) { return v * w / 640; };
    auto sy = [h](int v) { return v * h / 480; };
    int fTitle = std::max(14, sy(22));
    int fRow = std::max(12, sy(18));
    int fHint = std::max(10, sy(13));

    const uint32_t BG = 0x1A1E2E, CARD = 0x24283B, ROW = 0x1E2233, ACT = 0x2F3549,
                   BORDER = 0x565F89, GOLD = 0xF5C542, BODY = 0xE0E6FF, DIM = 0x9AA5CE, RED = 0xF7768E;

    // Dim the paused lower screen and draw BananaOS-style card
    fillRect(px, w, h, pitch, 0, 0, w, h, BG, 225);
    fillRect(px, w, h, pitch, sx(36), sy(24), sx(568), sy(432), CARD, 245);
    strokeRect(px, w, h, pitch, sx(36), sy(24), sx(568), sy(432), std::max(2, sx(2)), BORDER);

    st.font.draw(px, w, h, pitch, "DSCore 快捷菜单", sx(60), sy(40), fTitle, GOLD);
    st.font.draw(px, w, h, pitch, "实时生效 · 保留存档", sx(580), sy(46), fHint, DIM, 2);

    const char* labels[6] = {
        "继续游戏",
        "3D 分辨率",
        "3D 边缘平滑",
        "2D 滤镜",
        "重负载自适应",
        "退出游戏"
    };
    std::string vals[6] = {
        "",
        std::string("< ") + kScaleNames[st.scaleIdx] + " >",
        st.smooth ? "< 开 >" : "< 关 >",
        std::string("< ") + kFilter2dNames[st.filter2dIdx] + " >",
        st.adaptive ? "< 开 >" : "< 关 >",
        ""
    };

    for (int i = 0; i < 6; ++i) {
        int ry = sy(88 + i * 52);
        int rh = sy(44);
        bool act = (i == st.sel);
        fillRect(px, w, h, pitch, sx(56), ry, sx(528), rh, act ? ACT : ROW);
        strokeRect(px, w, h, pitch, sx(56), ry, sx(528), rh, act ? std::max(2, sx(2)) : 1, act ? GOLD : BORDER);
        uint32_t lc = (i == 5 && act) ? RED : (act ? GOLD : BODY);
        st.font.draw(px, w, h, pitch, labels[i], sx(76), ry + sy(12), fRow, lc);
        if (!vals[i].empty()) {
            st.font.draw(px, w, h, pitch, vals[i], sx(564), ry + sy(12), fRow, act ? GOLD : DIM, 2);
        }
    }

    st.font.draw(px, w, h, pitch, "↑/↓ 选择 · ←/→ 调整 · A 确认 · B 返回游戏", sx(320), sy(406), fHint, GOLD, 1);
    st.font.draw(px, w, h, pitch, "组合键：Menu+R1 存档 · Menu+L1 读档 · Menu+Y 换屏", sx(320), sy(428), fHint, DIM, 1);
}
