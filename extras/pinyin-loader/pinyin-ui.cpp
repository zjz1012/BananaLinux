// pinyin-ui.cpp — BananaOS-style DRM/KMS toggle UI for Pinyin IME hot-loader
// Core IME & hot-loader by LQ; UI & version safety lock by Zhimiao

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <algorithm>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#ifndef PREVIEW_ONLY
#include <dirent.h>
#include <poll.h>
#include <sys/mman.h>
#include <linux/input.h>
#include <xf86drm.h>
#include <xf86drmMode.h>
#endif

static constexpr int W = 640;
static constexpr int H = 480;

struct Canvas {
    int w = W, h = H;
    std::vector<uint32_t> px;
    Canvas(int w_ = W, int h_ = H) : w(w_), h(h_), px(w_ * h_, 0xFF1E2233) {}

    inline void blendPixel(int x, int y, uint32_t argb, uint8_t alpha) {
        if (x < 0 || x >= w || y < 0 || y >= h || alpha == 0) return;
        uint32_t &dst = px[y * w + x];
        if (alpha == 255) { dst = 0xFF000000 | (argb & 0xFFFFFF); return; }
        uint32_t sr = (argb >> 16) & 0xFF, sg = (argb >> 8) & 0xFF, sb = argb & 0xFF;
        uint32_t dr = (dst >> 16) & 0xFF, dg = (dst >> 8) & 0xFF, db = dst & 0xFF;
        uint32_t ia = 255 - alpha;
        dst = 0xFF000000 | (((sr * alpha + dr * ia) / 255) << 16) | (((sg * alpha + dg * ia) / 255) << 8) | ((sb * alpha + db * ia) / 255);
    }

    void fillRect(int x, int y, int rw, int rh, uint32_t col, uint8_t alpha = 255) {
        for (int j = std::max(0, y); j < std::min(h, y + rh); ++j)
            for (int i = std::max(0, x); i < std::min(w, x + rw); ++i)
                blendPixel(i, j, col, alpha);
    }

    void fillRoundRect(int x, int y, int rw, int rh, int r, uint32_t col, uint8_t alpha = 255) {
        for (int j = y; j < y + rh; ++j)
            for (int i = x; i < x + rw; ++i) {
                int dx = 0, dy = 0;
                if (i < x + r) dx = (x + r) - i; else if (i >= x + rw - r) dx = i - (x + rw - r - 1);
                if (j < y + r) dy = (y + r) - j; else if (j >= y + rh - r) dy = j - (y + rh - r - 1);
                if (dx * dx + dy * dy <= r * r) blendPixel(i, j, col, alpha);
            }
    }

    void strokeRoundRect(int x, int y, int rw, int rh, int r, int t, uint32_t col) {
        for (int j = y; j < y + rh; ++j)
            for (int i = x; i < x + rw; ++i) {
                int dx = 0, dy = 0;
                if (i < x + r) dx = (x + r) - i; else if (i >= x + rw - r) dx = i - (x + rw - r - 1);
                if (j < y + r) dy = (y + r) - j; else if (j >= y + rh - r) dy = j - (y + rh - r - 1);
                if (dx * dx + dy * dy > r * r) continue;
                int ix = x + t, iy = y + t, iw = rw - 2 * t, ih = rh - 2 * t, ir = std::max(0, r - t);
                bool inner = false;
                if (i >= ix && i < ix + iw && j >= iy && j < iy + ih) {
                    int idx = 0, idy = 0;
                    if (i < ix + ir) idx = (ix + ir) - i; else if (i >= ix + iw - ir) idx = i - (ix + iw - ir - 1);
                    if (j < iy + ir) idy = (iy + ir) - j; else if (j >= iy + ih - ir) idy = j - (iy + ih - ir - 1);
                    if (idx * idx + idy * idy <= ir * ir) inner = true;
                }
                if (!inner) blendPixel(i, j, col, 255);
            }
    }
};

static std::vector<uint32_t> utf8Decode(const std::string &s) {
    std::vector<uint32_t> out;
    size_t i = 0;
    while (i < s.size()) {
        uint8_t c = (uint8_t)s[i];
        uint32_t cp = 0;
        if (c < 0x80) { cp = c; i += 1; }
        else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { cp = ((c & 0x1F) << 6) | (s[i+1] & 0x3F); i += 2; }
        else if ((c & 0xF0) == 0xE0 && i + 2 < s.size()) { cp = ((c & 0x0F) << 12) | ((s[i+1] & 0x3F) << 6) | (s[i+2] & 0x3F); i += 3; }
        else if ((c & 0xF8) == 0xF0 && i + 3 < s.size()) { cp = ((c & 0x07) << 18) | ((s[i+1] & 0x3F) << 12) | ((s[i+2] & 0x3F) << 6) | (s[i+3] & 0x3F); i += 4; }
        else { i += 1; continue; }
        out.push_back(cp);
    }
    return out;
}

struct Font {
    FT_Library lib = nullptr;
    FT_Face face = nullptr;
    bool load(const std::string &path) {
        return FT_Init_FreeType(&lib) == 0 && FT_New_Face(lib, path.c_str(), 0, &face) == 0;
    }
    int measure(const std::string &text, int px) {
        if (!face) return 0;
        FT_Set_Pixel_Sizes(face, 0, px);
        int w = 0;
        for (uint32_t cp : utf8Decode(text))
            if (FT_Load_Char(face, cp, FT_LOAD_DEFAULT) == 0) w += face->glyph->advance.x >> 6;
        return w;
    }
    void draw(Canvas &cv, const std::string &text, int x, int y, int px, uint32_t col, bool center = false) {
        if (!face) return;
        FT_Set_Pixel_Sizes(face, 0, px);
        if (center) x -= measure(text, px) / 2;
        int penX = x, baseY = y + px;
        for (uint32_t cp : utf8Decode(text)) {
            if (FT_Load_Char(face, cp, FT_LOAD_RENDER) != 0) continue;
            FT_GlyphSlot g = face->glyph;
            int gx = penX + g->bitmap_left, gy = baseY - g->bitmap_top;
            for (unsigned row = 0; row < g->bitmap.rows; ++row)
                for (unsigned col_i = 0; col_i < g->bitmap.width; ++col_i)
                    cv.blendPixel(gx + col_i, gy + row, col, g->bitmap.buffer[row * g->bitmap.pitch + col_i]);
            penX += g->advance.x >> 6;
        }
    }
};

struct State {
    bool enabled = false;
    bool compatible = true;
    std::string version = "0.6.0.1";
};

static State queryState() {
    State st;
    std::ifstream vf("/etc/banana/version");
    if (vf) {
        std::getline(vf, st.version);
        while (!st.version.empty() && (st.version.back() == '\r' || st.version.back() == '\n' || st.version.back() == ' '))
            st.version.pop_back();
    } else {
        st.version = "未知";
    }
    st.compatible = (st.version == "0.6.0" || st.version == "0.6.0.1");
    std::ifstream mf("/proc/mounts");
    std::string line;
    while (std::getline(mf, line)) {
        if (line.find(" /usr/bin/banana-ui ") != std::string::npos) { st.enabled = true; break; }
    }
    return st;
}

static void renderUI(Canvas &cv, Font &font, const State &st) {
    cv.fillRect(0, 0, cv.w, cv.h, 0x1E2233);
    for (int y = 0; y < cv.h; y += 16) cv.fillRect(0, y, cv.w, 1, 0x252A40);
    for (int x = 0; x < cv.w; x += 16) cv.fillRect(x, 0, 1, cv.h, 0x252A40);

    cv.fillRoundRect(24, 24, 592, 432, 14, 0x24283B, 240);
    cv.strokeRoundRect(24, 24, 592, 432, 14, 2, 0x565F89);

    // Header
    cv.fillRoundRect(44, 44, 552, 62, 10, 0x1A1E2E);
    cv.strokeRoundRect(44, 44, 552, 62, 10, 2, 0x3B4261);
    font.draw(cv, "完整拼音输入法", 64, 56, 24, 0xF5C542);
    font.draw(cv, "热加载外挂 · LQ / Zhimiao", 392, 66, 14, 0x9AA5CE);

    // Main card
    uint32_t cardBorder = !st.compatible ? 0xF7768E : (st.enabled ? 0x41A6B5 : 0x3B4261);
    cv.fillRoundRect(44, 126, 552, 224, 12, 0x1A1E2E);
    cv.strokeRoundRect(44, 126, 552, 224, 12, 2, cardBorder);

    // Status pill
    if (!st.compatible) {
        cv.fillRoundRect(68, 150, 196, 36, 18, 0x4C1D24);
        cv.strokeRoundRect(68, 150, 196, 36, 18, 2, 0xF7768E);
        font.draw(cv, "⚠ 版本不兼容", 166, 157, 18, 0xF7768E, true);
    } else if (st.enabled) {
        cv.fillRoundRect(68, 150, 196, 36, 18, 0x1F4D3A);
        cv.strokeRoundRect(68, 150, 196, 36, 18, 2, 0x4FD6BE);
        font.draw(cv, "● 已启用拼音", 166, 157, 18, 0x73DACA, true);
    } else {
        cv.fillRoundRect(68, 150, 196, 36, 18, 0x33384D);
        cv.strokeRoundRect(68, 150, 196, 36, 18, 2, 0x565F89);
        font.draw(cv, "○ 原版界面", 166, 157, 18, 0xA9B1D6, true);
    }

    // Version badge
    std::string verText = "当前系统: " + st.version + (st.compatible ? "  (✓ 支持)" : "  (仅支持 0.6.0 / 0.6.0.1)");
    font.draw(cv, verText, 282, 159, 15, st.compatible ? 0x9ECE6A : 0xF7768E);

    // Info box
    cv.fillRoundRect(68, 206, 504, 68, 10, 0x24283B);
    cv.strokeRoundRect(68, 206, 504, 68, 10, 1, 0x414868);
    if (!st.compatible) {
        font.draw(cv, "安全保护已触发：为防止升级后黑屏或异常，已锁定挂载", 84, 218, 15, 0xF7768E);
        font.draw(cv, "请前往项目 Releases 下载适配新版本的外挂包", 84, 244, 14, 0xC0CAF5);
    } else if (st.enabled) {
        font.draw(cv, "搜索框已支持完整拼音选词（按 SELECT 搜中文游戏）", 84, 218, 15, 0xF5C542);
        font.draw(cv, "本次开机有效；按 A 恢复原版，或重启自动还原", 84, 244, 14, 0x9AA5CE);
    } else {
        font.draw(cv, "按 A 键热加载拼音输入法（无需刷机、不改系统分区）", 84, 218, 15, 0xC0CAF5);
        font.draw(cv, "切换后界面将短暂重启 1–2 秒并自动回到主菜单", 84, 244, 14, 0x9AA5CE);
    }

    // Bottom hint inside card
    font.draw(cv, "词库与外挂存放于 /data/pinyin-loader，升级系统不丢失", 68, 298, 14, 0x787C99);

    // Bottom buttons
    if (st.compatible) {
        cv.fillRoundRect(44, 376, 264, 52, 10, 0xF5C542);
        font.draw(cv, st.enabled ? "[A]  恢复原版 UI" : "[A]  启用拼音输入法", 176, 390, 20, 0x1A1B26, true);
    } else {
        cv.fillRoundRect(44, 376, 264, 52, 10, 0x33384D);
        font.draw(cv, "[A]  已锁定 (版本不符)", 176, 390, 18, 0x787C99, true);
    }

    cv.fillRoundRect(332, 376, 264, 52, 10, 0x2F3549);
    cv.strokeRoundRect(332, 376, 264, 52, 10, 2, 0x7AA2F7);
    font.draw(cv, "[B]  返回主菜单", 464, 390, 20, 0xE0E6FF, true);
}

static void savePPM(const Canvas &cv, const std::string &path) {
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", cv.w, cv.h);
    for (uint32_t p : cv.px) {
        uint8_t rgb[3] = { uint8_t((p >> 16) & 0xFF), uint8_t((p >> 8) & 0xFF), uint8_t(p & 0xFF) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static std::string findFont() {
    const char *paths[] = {
        "/usr/share/banana/rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf",
        "ui/assets/rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf",
    };
    struct stat sb;
    for (auto p : paths) if (stat(p, &sb) == 0) return p;
    return paths[0];
}

int main(int argc, char **argv) {
    Font font;
    if (!font.load(findFont())) { fprintf(stderr, "Failed to load font\n"); return 1; }

    if (argc >= 3 && std::string(argv[1]) == "--preview") {
        Canvas cv;
        State st;
        std::string mode = (argc >= 4) ? argv[3] : "disabled";
        if (mode == "enabled") { st.enabled = true; st.compatible = true; st.version = "0.6.0.1"; }
        else if (mode == "mismatch") { st.enabled = false; st.compatible = false; st.version = "0.7.0"; }
        else { st.enabled = false; st.compatible = true; st.version = "0.6.0.1"; }
        renderUI(cv, font, st);
        savePPM(cv, argv[2]);
        return 0;
    }

#ifndef PREVIEW_ONLY
    int drmFd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (drmFd < 0) drmFd = open("/dev/dri/card1", O_RDWR | O_CLOEXEC);
    if (drmFd < 0) return 1;

    drmModeRes *res = drmModeGetResources(drmFd);
    drmModeConnector *conn = nullptr;
    for (int i = 0; res && i < res->count_connectors; ++i) {
        drmModeConnector *c = drmModeGetConnector(drmFd, res->connectors[i]);
        if (c && c->connection == DRM_MODE_CONNECTED && c->count_modes > 0) { conn = c; break; }
        if (c) drmModeFreeConnector(c);
    }
    if (!conn) return 1;

    drmModeEncoder *enc = conn->encoder_id ? drmModeGetEncoder(drmFd, conn->encoder_id) : nullptr;
    uint32_t crtcId = enc ? enc->crtc_id : (res->count_crtcs > 0 ? res->crtcs[0] : 0);
    drmModeModeInfo mode = conn->modes[0];
    drmModeCrtc *savedCrtc = drmModeGetCrtc(drmFd, crtcId);

    drm_mode_create_dumb creq{};
    creq.width = mode.hdisplay; creq.height = mode.vdisplay; creq.bpp = 32;
    drmIoctl(drmFd, DRM_IOCTL_MODE_CREATE_DUMB, &creq);
    uint32_t fbId = 0;
    drmModeAddFB(drmFd, creq.width, creq.height, 24, 32, creq.pitch, creq.handle, &fbId);
    drm_mode_map_dumb mreq{}; mreq.handle = creq.handle;
    drmIoctl(drmFd, DRM_IOCTL_MODE_MAP_DUMB, &mreq);
    uint8_t *fbMap = (uint8_t *)mmap(nullptr, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED, drmFd, mreq.offset);

    auto blit = [&](const Canvas &cv) {
        for (int y = 0; y < (int)creq.height; ++y) {
            int sy = y * cv.h / (int)creq.height;
            uint32_t *row = (uint32_t *)(fbMap + y * creq.pitch);
            for (int x = 0; x < (int)creq.width; ++x)
                row[x] = cv.px[sy * cv.w + (x * cv.w / (int)creq.width)];
        }
        drmModeSetCrtc(drmFd, crtcId, fbId, 0, 0, &conn->connector_id, 1, &mode);
    };

    std::vector<pollfd> fds;
    DIR *d = opendir("/dev/input");
    if (d) {
        while (auto *e = readdir(d)) {
            if (strncmp(e->d_name, "event", 5) == 0) {
                int fd = open((std::string("/dev/input/") + e->d_name).c_str(), O_RDONLY | O_NONBLOCK);
                if (fd >= 0) fds.push_back({fd, POLLIN, 0});
            }
        }
        closedir(d);
    }

    Canvas cv;
    State st = queryState();
    renderUI(cv, font, st);
    blit(cv);

    bool quit = false;
    while (!quit) {
        if (poll(fds.data(), fds.size(), 1000) > 0) {
            for (auto &pf : fds) {
                if (!(pf.revents & POLLIN)) continue;
                input_event ev;
                while (read(pf.fd, &ev, sizeof(ev)) == sizeof(ev)) {
                    if (ev.type == EV_KEY && ev.value == 1) {
                        if (ev.code == BTN_EAST || ev.code == KEY_ESC || ev.code == BTN_B) {
                            quit = true;
                        } else if ((ev.code == BTN_SOUTH || ev.code == KEY_ENTER || ev.code == BTN_A) && st.compatible) {
                            if (st.enabled) system("sh /data/pinyin-loader/toggle.sh disable");
                            else system("sh /data/pinyin-loader/toggle.sh enable");
                            quit = true;
                        }
                    }
                }
            }
        }
    }

    for (auto &pf : fds) close(pf.fd);
    if (savedCrtc) {
        drmModeSetCrtc(drmFd, savedCrtc->crtc_id, savedCrtc->buffer_id, savedCrtc->x, savedCrtc->y, &conn->connector_id, 1, &savedCrtc->mode);
        drmModeFreeCrtc(savedCrtc);
    }
    munmap(fbMap, creq.size);
    drmModeRmFB(drmFd, fbId);
    drm_mode_destroy_dumb dreq{creq.handle};
    drmIoctl(drmFd, DRM_IOCTL_MODE_DESTROY_DUMB, &dreq);
    close(drmFd);
#endif
    return 0;
}
