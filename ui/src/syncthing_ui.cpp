// syncthing-ui.cpp — BananaOS-style DRM/KMS toggle UI for Syncthing (/data/syncthing)
// Author: Zhimiao
// Build (device): aarch64-linux-gnu-g++ -O2 -std=c++17 syncthing-ui.cpp -I/usr/include/libdrm -I/usr/include/freetype2 -ldrm -lfreetype -o syncthing-ui
// Build (preview): g++ -O2 -std=c++17 -DPREVIEW_ONLY syncthing-ui.cpp -I/usr/include/freetype2 -lfreetype -o syncthing-ui-preview

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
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
    Canvas(int w_ = W, int h_ = H) : w(w_), h(h_), px(w_ * h_, 0xFF1A1B26) {}

    inline void blendPixel(int x, int y, uint32_t argb, uint8_t alpha) {
        if (x < 0 || x >= w || y < 0 || y >= h || alpha == 0) return;
        uint32_t &dst = px[y * w + x];
        if (alpha == 255) { dst = 0xFF000000 | (argb & 0xFFFFFF); return; }
        uint32_t sr = (argb >> 16) & 0xFF, sg = (argb >> 8) & 0xFF, sb = argb & 0xFF;
        uint32_t dr = (dst >> 16) & 0xFF, dg = (dst >> 8) & 0xFF, db = dst & 0xFF;
        uint32_t ia = 255 - alpha;
        uint32_t rr = (sr * alpha + dr * ia) / 255;
        uint32_t rg = (sg * alpha + dg * ia) / 255;
        uint32_t rb = (sb * alpha + db * ia) / 255;
        dst = 0xFF000000 | (rr << 16) | (rg << 8) | rb;
    }

    void fillRect(int x, int y, int rw, int rh, uint32_t col, uint8_t alpha = 255) {
        for (int j = std::max(0, y); j < std::min(h, y + rh); ++j)
            for (int i = std::max(0, x); i < std::min(w, x + rw); ++i)
                blendPixel(i, j, col, alpha);
    }

    void fillRoundRect(int x, int y, int rw, int rh, int r, uint32_t col, uint8_t alpha = 255) {
        for (int j = y; j < y + rh; ++j) {
            for (int i = x; i < x + rw; ++i) {
                int dx = 0, dy = 0;
                if (i < x + r) dx = (x + r) - i;
                else if (i >= x + rw - r) dx = i - (x + rw - r - 1);
                if (j < y + r) dy = (y + r) - j;
                else if (j >= y + rh - r) dy = j - (y + rh - r - 1);
                if (dx * dx + dy * dy <= r * r) blendPixel(i, j, col, alpha);
            }
        }
    }

    void strokeRoundRect(int x, int y, int rw, int rh, int r, int t, uint32_t col) {
        for (int j = y; j < y + rh; ++j) {
            for (int i = x; i < x + rw; ++i) {
                bool outer = true, inner = false;
                int dx = 0, dy = 0;
                if (i < x + r) dx = (x + r) - i;
                else if (i >= x + rw - r) dx = i - (x + rw - r - 1);
                if (j < y + r) dy = (y + r) - j;
                else if (j >= y + rh - r) dy = j - (y + rh - r - 1);
                if (dx * dx + dy * dy > r * r) outer = false;

                int ix = x + t, iy = y + t, iw = rw - 2 * t, ih = rh - 2 * t, ir = std::max(0, r - t);
                if (i >= ix && i < ix + iw && j >= iy && j < iy + ih) {
                    int idx = 0, idy = 0;
                    if (i < ix + ir) idx = (ix + ir) - i;
                    else if (i >= ix + iw - ir) idx = i - (ix + iw - ir - 1);
                    if (j < iy + ir) idy = (iy + ir) - j;
                    else if (j >= iy + ih - ir) idy = j - (iy + ih - ir - 1);
                    if (idx * idx + idy * idy <= ir * ir) inner = true;
                }
                if (outer && !inner) blendPixel(i, j, col, 255);
            }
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
        if (FT_Init_FreeType(&lib) != 0) return false;
        if (FT_New_Face(lib, path.c_str(), 0, &face) != 0) return false;
        return true;
    }
    int measure(const std::string &text, int px) {
        if (!face) return 0;
        FT_Set_Pixel_Sizes(face, 0, px);
        int w = 0;
        for (uint32_t cp : utf8Decode(text)) {
            if (FT_Load_Char(face, cp, FT_LOAD_DEFAULT) == 0)
                w += face->glyph->advance.x >> 6;
        }
        return w;
    }
    void draw(Canvas &cv, const std::string &text, int x, int y, int px, uint32_t col, bool center = false) {
        if (!face) return;
        FT_Set_Pixel_Sizes(face, 0, px);
        if (center) x -= measure(text, px) / 2;
        int penX = x;
        int baseY = y + px;
        for (uint32_t cp : utf8Decode(text)) {
            if (FT_Load_Char(face, cp, FT_LOAD_RENDER) != 0) continue;
            FT_GlyphSlot g = face->glyph;
            int gx = penX + g->bitmap_left;
            int gy = baseY - g->bitmap_top;
            for (unsigned row = 0; row < g->bitmap.rows; ++row)
                for (unsigned col_i = 0; col_i < g->bitmap.width; ++col_i)
                    cv.blendPixel(gx + col_i, gy + row, col, g->bitmap.buffer[row * g->bitmap.pitch + col_i]);
            penX += g->advance.x >> 6;
        }
    }
};

struct State {
    bool running = false;
    std::string pid;
    std::string ip;
};

static std::string runCmd(const char *cmd) {
    FILE *p = popen(cmd, "r");
    if (!p) return "";
    char buf[256];
    std::string out;
    if (fgets(buf, sizeof(buf), p)) out = buf;
    pclose(p);
    while (!out.empty() && (out.back() == '\n' || out.back() == '\r' || out.back() == ' ')) out.pop_back();
    return out;
}

static State queryState() {
    State st;
    std::ifstream pf("/data/syncthing/syncthing.pid");
    if (pf) {
        std::getline(pf, st.pid);
        if (!st.pid.empty()) {
            std::string chk = "/proc/" + st.pid;
            struct stat sb;
            if (stat(chk.c_str(), &sb) == 0) st.running = true;
            else st.pid.clear();
        }
    }
    st.ip = runCmd("ip -4 addr show wlan0 2>/dev/null | awk '/inet / {print $2}' | cut -d/ -f1 | head -n1");
    if (st.ip.empty()) st.ip = "未连接 Wi-Fi";
    return st;
}

static void renderUI(Canvas &cv, Font &font, const State &st) {
    // BananaOS dark navy background + subtle pixel grid
    cv.fillRect(0, 0, cv.w, cv.h, 0x1E2233);
    for (int y = 0; y < cv.h; y += 16) cv.fillRect(0, y, cv.w, 1, 0x252A40);
    for (int x = 0; x < cv.w; x += 16) cv.fillRect(x, 0, 1, cv.h, 0x252A40);

    // Outer BananaOS-style frame
    cv.fillRoundRect(24, 24, 592, 432, 14, 0x24283B, 240);
    cv.strokeRoundRect(24, 24, 592, 432, 14, 2, 0x565F89);

    // Header bar
    cv.fillRoundRect(44, 44, 552, 62, 10, 0x1A1E2E);
    cv.strokeRoundRect(44, 44, 552, 62, 10, 2, 0x3B4261);
    font.draw(cv, "Syncthing 存档同步", 64, 56, 24, 0xF5C542);
    font.draw(cv, "纯 /data 外挂版 · by Zhimiao", 390, 66, 14, 0x9AA5CE);

    // Main status card
    cv.fillRoundRect(44, 126, 552, 224, 12, 0x1A1E2E);
    cv.strokeRoundRect(44, 126, 552, 224, 12, 2, st.running ? 0x41A6B5 : 0x3B4261);

    // Status pill
    if (st.running) {
        cv.fillRoundRect(68, 150, 168, 36, 18, 0x1F4D3A);
        cv.strokeRoundRect(68, 150, 168, 36, 18, 2, 0x4FD6BE);
        font.draw(cv, "● 运行中", 152, 157, 18, 0x73DACA, true);
        font.draw(cv, "PID: " + st.pid, 254, 159, 16, 0x9AA5CE);
    } else {
        cv.fillRoundRect(68, 150, 168, 36, 18, 0x33384D);
        cv.strokeRoundRect(68, 150, 168, 36, 18, 2, 0x565F89);
        font.draw(cv, "○ 已停止", 152, 157, 18, 0xA9B1D6, true);
        font.draw(cv, "未占用后台电量", 254, 159, 16, 0x787C99);
    }

    // Web UI URL box
    cv.fillRoundRect(68, 206, 504, 62, 10, 0x24283B);
    cv.strokeRoundRect(68, 206, 504, 62, 10, 1, 0x414868);
    font.draw(cv, "网页管理地址（手机 / 电脑同一 Wi-Fi 浏览器打开）", 84, 214, 14, 0x9AA5CE);
    std::string url = (st.ip.find('.') != std::string::npos) ? ("http://" + st.ip + ":8384") : st.ip;
    font.draw(cv, url, 84, 236, 22, st.running ? 0xF5C542 : 0x787C99);

    // Helpful tip
    if (st.running) {
        font.draw(cv, "提示：添加同步目录 /data/saves 即可跨设备同步存档", 68, 286, 15, 0xC0CAF5);
        font.draw(cv, "同步完成后可按 A 关闭服务以节省电量", 68, 312, 14, 0x787C99);
    } else {
        font.draw(cv, "按 A 键立即在后台启动 Syncthing 同步服务", 68, 286, 16, 0xC0CAF5);
        font.draw(cv, "配置与同步关系保存在 /data/syncthing，升级系统不丢失", 68, 312, 14, 0x787C99);
    }

    // Bottom button bar (BananaOS style)
    // Primary button [A]
    cv.fillRoundRect(44, 376, 264, 52, 10, 0xF5C542);
    font.draw(cv, st.running ? "[A]  停止服务" : "[A]  开启服务", 176, 390, 20, 0x1A1B26, true);

    // Secondary button [B]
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
        "/data/syncthing/fusion-pixel-12px-proportional-zh_hans.ttf",
        "ui/assets/rnds/fonts/fusion-pixel-12px-proportional-zh_hans.ttf",
    };
    struct stat sb;
    for (auto p : paths) if (stat(p, &sb) == 0) return p;
    return paths[0];
}

int main(int argc, char **argv) {
    Font font;
    if (!font.load(findFont())) {
        fprintf(stderr, "Failed to load font\n");
        return 1;
    }

    if (argc >= 3 && std::string(argv[1]) == "--preview") {
        Canvas cv;
        State st;
        st.running = (argc >= 4 && std::string(argv[3]) == "running");
        st.pid = "1428";
        st.ip = "192.168.1.108";
        renderUI(cv, font, st);
        savePPM(cv, argv[2]);
        return 0;
    }

#ifndef PREVIEW_ONLY
    // Open DRM device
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
    creq.width = mode.hdisplay;
    creq.height = mode.vdisplay;
    creq.bpp = 32;
    drmIoctl(drmFd, DRM_IOCTL_MODE_CREATE_DUMB, &creq);
    uint32_t fbId = 0;
    drmModeAddFB(drmFd, creq.width, creq.height, 24, 32, creq.pitch, creq.handle, &fbId);
    drm_mode_map_dumb mreq{};
    mreq.handle = creq.handle;
    drmIoctl(drmFd, DRM_IOCTL_MODE_MAP_DUMB, &mreq);
    uint8_t *fbMap = (uint8_t *)mmap(nullptr, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED, drmFd, mreq.offset);

    auto blit = [&](const Canvas &cv) {
        for (int y = 0; y < (int)creq.height; ++y) {
            int sy = y * cv.h / (int)creq.height;
            uint32_t *row = (uint32_t *)(fbMap + y * creq.pitch);
            for (int x = 0; x < (int)creq.width; ++x) {
                int sx = x * cv.w / (int)creq.width;
                row[x] = cv.px[sy * cv.w + sx];
            }
        }
        drmModeSetCrtc(drmFd, crtcId, fbId, 0, 0, &conn->connector_id, 1, &mode);
    };

    // Open evdev inputs
    std::vector<pollfd> fds;
    DIR *d = opendir("/dev/input");
    if (d) {
        while (auto *e = readdir(d)) {
            if (strncmp(e->d_name, "event", 5) == 0) {
                std::string p = std::string("/dev/input/") + e->d_name;
                int fd = open(p.c_str(), O_RDONLY | O_NONBLOCK);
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
        int r = poll(fds.data(), fds.size(), 1000);
        if (r > 0) {
            for (auto &pf : fds) {
                if (!(pf.revents & POLLIN)) continue;
                input_event ev;
                while (read(pf.fd, &ev, sizeof(ev)) == sizeof(ev)) {
                    if (ev.type == EV_KEY && ev.value == 1) {
                        if (ev.code == BTN_EAST || ev.code == KEY_ESC || ev.code == BTN_B) {
                            quit = true;
                        } else if (ev.code == BTN_SOUTH || ev.code == KEY_ENTER || ev.code == BTN_A) {
                            if (st.running) system("sh /data/syncthing/stop.sh >/dev/null 2>&1");
                            else system("sh /data/syncthing/start.sh >/dev/null 2>&1");
                            usleep(300000);
                            st = queryState();
                            renderUI(cv, font, st);
                            blit(cv);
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
