// Derived from BananaOS Randomizer, MIT. See repository LICENSE.
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define unlink _unlink
#else
#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
#include "../randomizer/randomizer-font.h"

static bool gLight = false;	// the menu's theme: false dark, true light

#ifdef _WIN32
#define MAKE_DIR(p) _mkdir(p)
#else
#define MAKE_DIR(p) mkdir((p), 0755)
#endif

static void localTime(time_t t, struct tm *out)
{
#ifdef _WIN32
	localtime_s(out, &t);
#else
	localtime_r(&t, out);
#endif
}

/* ---- DRM/KMS + evdev, the same minimal shim the other standalone apps use ---- */
#ifndef _WIN32
#define DRM_IOCTL_BASE 'd'
#define DRM_IO(nr) _IO(DRM_IOCTL_BASE, nr)
#define DRM_IOWR(nr, type) _IOWR(DRM_IOCTL_BASE, nr, type)
#define DRM_MODE_CONNECTED 1
#define DRM_MODE_CONNECTOR_DSI 16
#define DRM_MODE_CONNECTOR_VIRTUAL 15
#define DRM_MODE_CONNECTOR_eDP 14

struct drm_mode_modeinfo {
	uint32_t clock;
	uint16_t hdisplay, hsync_start, hsync_end, htotal, hskew;
	uint16_t vdisplay, vsync_start, vsync_end, vtotal, vscan;
	uint32_t vrefresh, flags, type;
	char name[32];
};
struct drm_mode_card_res {
	uint64_t fb_id_ptr, crtc_id_ptr, connector_id_ptr, encoder_id_ptr;
	uint32_t count_fbs, count_crtcs, count_connectors, count_encoders;
	uint32_t min_width, max_width, min_height, max_height;
};
struct drm_mode_get_connector {
	uint64_t encoders_ptr, modes_ptr, props_ptr, prop_values_ptr;
	uint32_t count_modes, count_props, count_encoders, encoder_id, connector_id;
	uint32_t connector_type, connector_type_id, connection, mm_width, mm_height, subpixel, pad;
};
struct drm_mode_get_encoder {
	uint32_t encoder_id, encoder_type, crtc_id, possible_crtcs, possible_clones;
};
struct drm_mode_crtc {
	uint64_t set_connectors_ptr;
	uint32_t count_connectors, crtc_id, fb_id, x, y, gamma_size, mode_valid;
	struct drm_mode_modeinfo mode;
};
struct drm_mode_create_dumb { uint32_t height, width, bpp, flags, handle, pitch; uint64_t size; };
struct drm_mode_map_dumb { uint32_t handle, pad; uint64_t offset; };
struct drm_mode_destroy_dumb { uint32_t handle; };
struct drm_mode_fb_cmd { uint32_t fb_id, width, height, pitch, bpp, depth, handle; };

#define DRM_IOCTL_SET_MASTER DRM_IO(0x1e)
#define DRM_IOCTL_DROP_MASTER DRM_IO(0x1f)
#define DRM_IOCTL_MODE_GETRESOURCES DRM_IOWR(0xA0, struct drm_mode_card_res)
#define DRM_IOCTL_MODE_GETCRTC DRM_IOWR(0xA1, struct drm_mode_crtc)
#define DRM_IOCTL_MODE_SETCRTC DRM_IOWR(0xA2, struct drm_mode_crtc)
#define DRM_IOCTL_MODE_GETENCODER DRM_IOWR(0xA6, struct drm_mode_get_encoder)
#define DRM_IOCTL_MODE_GETCONNECTOR DRM_IOWR(0xA7, struct drm_mode_get_connector)
#define DRM_IOCTL_MODE_ADDFB DRM_IOWR(0xAE, struct drm_mode_fb_cmd)
#define DRM_IOCTL_MODE_RMFB DRM_IOWR(0xAF, unsigned int)
#define DRM_IOCTL_MODE_CREATE_DUMB DRM_IOWR(0xB2, struct drm_mode_create_dumb)
#define DRM_IOCTL_MODE_MAP_DUMB DRM_IOWR(0xB3, struct drm_mode_map_dumb)
#define DRM_IOCTL_MODE_DESTROY_DUMB DRM_IOWR(0xB4, struct drm_mode_destroy_dumb)

namespace banana {

enum class Key { UP, DOWN, LEFT, RIGHT, A, B, X, Y, L, R, SELECT, START, UNKNOWN };

struct InputEvent {
	enum Type { PRESS, RELEASE, TOUCH_UP } type;
	Key key = Key::UNKNOWN;
	int screen = 1;
	int x = 0, y = 0;
};

static int drm_ioctl(int fd, unsigned long req, void *arg)
{
	int ret;
	do {
		ret = ioctl(fd, req, arg);
	} while (ret == -1 && (errno == EINTR || errno == EAGAIN));
	return ret;
}

static const char *conn_str(uint32_t t)
{
	if (t == DRM_MODE_CONNECTOR_DSI) return "DSI";
	if (t == DRM_MODE_CONNECTOR_VIRTUAL) return "Virtual";
	if (t == DRM_MODE_CONNECTOR_eDP) return "eDP";
	return "Other";
}

class Display {
	struct Panel {
		uint32_t connector_id = 0, crtc_id = 0;
		struct drm_mode_modeinfo mode = {};
		struct drm_mode_crtc saved_crtc = {};
		bool has_saved = false, connected = false;
		int w = 640, h = 480, front = 0;
		struct {
			uint32_t fb_id = 0, handle = 0, pitch = 0;
			uint64_t size = 0;
			uint32_t *map = nullptr;
		} bufs[2];
	} panels[2];
	int drm_fd = -1;

	bool alloc_fb(Panel &p, int idx)
	{
		struct drm_mode_create_dumb creq = { (uint32_t)p.h, (uint32_t)p.w, 32, 0, 0, 0, 0 };
		if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_CREATE_DUMB, &creq) < 0) return false;
		p.bufs[idx].handle = creq.handle;
		p.bufs[idx].pitch = creq.pitch;
		p.bufs[idx].size = creq.size;
		struct drm_mode_fb_cmd fbcmd = { 0, (uint32_t)p.w, (uint32_t)p.h, creq.pitch, 32, 24, creq.handle };
		if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_ADDFB, &fbcmd) < 0) return false;
		p.bufs[idx].fb_id = fbcmd.fb_id;
		struct drm_mode_map_dumb mreq = { creq.handle, 0, 0 };
		if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_MAP_DUMB, &mreq) < 0) return false;
		p.bufs[idx].map = (uint32_t *)mmap(0, creq.size, PROT_READ | PROT_WRITE, MAP_SHARED, drm_fd, mreq.offset);
		if (p.bufs[idx].map == MAP_FAILED) {
			p.bufs[idx].map = nullptr;
			return false;
		}
		memset(p.bufs[idx].map, 0, creq.size);
		return true;
	}

public:
	~Display()
	{
		if (drm_fd < 0) return;
		for (int p = 0; p < 2; ++p) {
			if (!panels[p].connected) continue;
			if (panels[p].has_saved) {
				panels[p].saved_crtc.set_connectors_ptr = (uintptr_t)&panels[p].connector_id;
				panels[p].saved_crtc.count_connectors = 1;
				drm_ioctl(drm_fd, DRM_IOCTL_MODE_SETCRTC, &panels[p].saved_crtc);
			}
			for (int b = 0; b < 2; ++b) {
				if (panels[p].bufs[b].map) munmap(panels[p].bufs[b].map, panels[p].bufs[b].size);
				if (panels[p].bufs[b].fb_id) drm_ioctl(drm_fd, DRM_IOCTL_MODE_RMFB, &panels[p].bufs[b].fb_id);
				if (panels[p].bufs[b].handle) {
					struct drm_mode_destroy_dumb d = { panels[p].bufs[b].handle };
					drm_ioctl(drm_fd, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
				}
			}
		}
		drm_ioctl(drm_fd, DRM_IOCTL_DROP_MASTER, nullptr);
		close(drm_fd);
	}

	bool open(const std::string &want_top, std::string &error)
	{
		drm_fd = ::open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
		if (drm_fd < 0) {
			error = "Cannot open /dev/dri/card0";
			return false;
		}
		drm_ioctl(drm_fd, DRM_IOCTL_SET_MASTER, nullptr);

		struct drm_mode_card_res res = {};
		if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) {
			error = "DRM GETRESOURCES failed";
			return false;
		}
		std::vector<uint32_t> conn_ids(res.count_connectors), crtc_ids(res.count_crtcs),
			fb_ids(res.count_fbs), enc_ids(res.count_encoders);
		res.connector_id_ptr = (uintptr_t)conn_ids.data();
		res.crtc_id_ptr = (uintptr_t)crtc_ids.data();
		res.fb_id_ptr = (uintptr_t)fb_ids.data();
		res.encoder_id_ptr = (uintptr_t)enc_ids.data();
		if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) {
			error = "DRM GETRESOURCES 2 failed";
			return false;
		}

		uint32_t used_crtcs = 0;
		for (uint32_t i = 0; i < res.count_connectors; ++i) {
			struct drm_mode_get_connector conn = {};
			conn.connector_id = conn_ids[i];
			if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0) continue;
			if (conn.connection != DRM_MODE_CONNECTED || conn.count_modes == 0) continue;

			std::vector<struct drm_mode_modeinfo> modes(conn.count_modes);
			std::vector<uint32_t> c_encs(conn.count_encoders), props(conn.count_props);
			std::vector<uint64_t> pvals(conn.count_props);
			conn.modes_ptr = (uintptr_t)modes.data();
			conn.encoders_ptr = (uintptr_t)c_encs.data();
			conn.props_ptr = (uintptr_t)props.data();
			conn.prop_values_ptr = (uintptr_t)pvals.data();
			if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETCONNECTOR, &conn) < 0) continue;

			char cname[32];
			snprintf(cname, sizeof(cname), "%s-%u", conn_str(conn.connector_type), conn.connector_type_id);
			Panel *target = nullptr;
			if (want_top == cname && !panels[0].connected) target = &panels[0];
			else if (!panels[1].connected) target = &panels[1];
			else if (!panels[0].connected) target = &panels[0];
			if (!target) continue;

			target->connector_id = conn.connector_id;
			target->mode = modes[0];
			target->w = modes[0].hdisplay;
			target->h = modes[0].vdisplay;

			uint32_t crtc_id = 0;
			if (conn.encoder_id) {
				struct drm_mode_get_encoder enc = {};
				enc.encoder_id = conn.encoder_id;
				if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETENCODER, &enc) == 0) crtc_id = enc.crtc_id;
			}
			for (uint32_t e = 0; e < conn.count_encoders && !crtc_id; ++e) {
				struct drm_mode_get_encoder enc = {};
				enc.encoder_id = c_encs[e];
				if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETENCODER, &enc) < 0) continue;
				for (uint32_t c = 0; c < res.count_crtcs; ++c) {
					if ((enc.possible_crtcs & (1u << c)) && !(used_crtcs & (1u << c))) {
						crtc_id = crtc_ids[c];
						used_crtcs |= (1u << c);
						break;
					}
				}
			}
			if (crtc_id) {
				target->crtc_id = crtc_id;
				target->saved_crtc.crtc_id = crtc_id;
				if (drm_ioctl(drm_fd, DRM_IOCTL_MODE_GETCRTC, &target->saved_crtc) == 0) target->has_saved = true;
				if (alloc_fb(*target, 0) && alloc_fb(*target, 1)) target->connected = true;
			}
		}
		if (!panels[0].connected && panels[1].connected) std::swap(panels[0], panels[1]);
		if (!panels[0].connected) {
			error = "No connected DRM panel";
			return false;
		}
		return true;
	}

	int width() const { return panels[0].w; }
	int height() const { return panels[0].h; }

	void present(const uint32_t *screens[2])
	{
		for (int i = 0; i < 2; ++i) {
			Panel &p = panels[i];
			if (!p.connected || !screens[i]) continue;
			uint32_t *dst = p.bufs[p.front].map;
			memcpy(dst, screens[i], (size_t)p.w * p.h * 4);
			struct drm_mode_crtc setc = {};
			setc.crtc_id = p.crtc_id;
			setc.fb_id = p.bufs[p.front].fb_id;
			setc.set_connectors_ptr = (uintptr_t)&p.connector_id;
			setc.count_connectors = 1;
			setc.mode = p.mode;
			setc.mode_valid = 1;
			drm_ioctl(drm_fd, DRM_IOCTL_MODE_SETCRTC, &setc);
			p.front ^= 1;
		}
	}
};

class Input {
	struct Dev {
		int fd = -1;
		bool touch = false;
		int slot = 0;
		int tx[10] = {}, ty[10] = {}, tid[10] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
		int min_x = 0, max_x = 0, min_y = 0, max_y = 0;
	};
	std::vector<Dev> devs;
	int scr_w = 640, scr_h = 480;

	static bool testBit(const unsigned long *bits, int n)
	{
		return (bits[n / (8 * sizeof(long))] >> (n % (8 * sizeof(long)))) & 1;
	}

	// the handhelds' layout: A is east, B south, X north, Y west (both device trees)
	static Key mapKey(int code)
	{
		switch (code) {
		case BTN_DPAD_LEFT: case KEY_LEFT: return Key::LEFT;
		case BTN_DPAD_RIGHT: case KEY_RIGHT: return Key::RIGHT;
		case BTN_DPAD_UP: case KEY_UP: return Key::UP;
		case BTN_DPAD_DOWN: case KEY_DOWN: return Key::DOWN;
		case BTN_EAST: case KEY_ENTER: return Key::A;
		case BTN_SOUTH: case KEY_BACKSPACE: case KEY_ESC: return Key::B;
		case BTN_NORTH: case KEY_X: return Key::X;
		case BTN_WEST: case KEY_Y: return Key::Y;
		case BTN_TL: case BTN_TL2: case KEY_PAGEUP: return Key::L;
		case BTN_TR: case BTN_TR2: case KEY_PAGEDOWN: return Key::R;
		case BTN_START: case KEY_S: return Key::START;
		case BTN_SELECT: case KEY_TAB: return Key::SELECT;
		default: return Key::UNKNOWN;
		}
	}

public:
	bool debug = false;

	~Input()
	{
		for (auto &d : devs)
			if (d.fd >= 0) close(d.fd);
	}

	void open(int w, int h)
	{
		for (auto &d : devs)
			if (d.fd >= 0) close(d.fd);
		devs.clear();
		scr_w = w;
		scr_h = h;
		DIR *dir = opendir("/dev/input");
		if (!dir) return;
		struct dirent *ent;
		while ((ent = readdir(dir)) != nullptr) {
			if (strncmp(ent->d_name, "event", 5) != 0) continue;
			std::string path = std::string("/dev/input/") + ent->d_name;
			int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
			if (fd < 0) continue;

			// what the menu asks evdev before it keeps a device (ui/src/input.cpp): a touchscreen by its
			// multitouch axes, a pad by the keys it actually reports. Names are not trusted.
			unsigned long keys[KEY_MAX / (8 * sizeof(long)) + 1] = {};
			unsigned long absbits[ABS_MAX / (8 * sizeof(long)) + 1] = {};
			ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
			ioctl(fd, EVIOCGBIT(EV_ABS, sizeof absbits), absbits);

			Dev d;
			d.fd = fd;
			bool mt = testBit(absbits, ABS_MT_POSITION_X) && testBit(absbits, ABS_MT_POSITION_Y);
			bool st = !mt && testBit(absbits, ABS_X) && testBit(absbits, ABS_Y) && testBit(keys, BTN_TOUCH);
			bool pad = false;
			for (int k = KEY_ESC; k < KEY_MAX && !pad; k++)
				if (testBit(keys, k) && mapKey(k) != Key::UNKNOWN) pad = true;
			if (testBit(absbits, ABS_HAT0X)) pad = true;

			if (mt || st) {
				d.touch = true;
				struct input_absinfo ax = {}, ay = {};
				ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_X : ABS_X), &ax);
				ioctl(fd, EVIOCGABS(mt ? ABS_MT_POSITION_Y : ABS_Y), &ay);
				d.min_x = ax.minimum;
				d.max_x = ax.maximum;
				d.min_y = ay.minimum;
				d.max_y = ay.maximum;
			} else if (!pad) {
				close(fd);
				continue;
			}
			if (debug) {
				char iname[128] = {};
				ioctl(fd, EVIOCGNAME(sizeof(iname) - 1), iname);
				fprintf(stderr, "randomizer: input %s \"%s\" %s\n", path.c_str(), iname,
					d.touch ? "touch" : "pad");
			}
			devs.push_back(d);
		}
		closedir(dir);
	}

	std::vector<int> fds() const
	{
		std::vector<int> out;
		for (const auto &d : devs) out.push_back(d.fd);
		return out;
	}

	void read(int fd, std::function<void(const InputEvent &)> cb)
	{
		Dev *dev = nullptr;
		for (auto &d : devs)
			if (d.fd == fd) {
				dev = &d;
				break;
			}
		if (!dev) return;
		struct input_event ev;
		while (::read(fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
			if (debug && ev.type == EV_KEY) fprintf(stderr, "randomizer: key %d = %d\n", ev.code, ev.value);
			if (dev->touch) {
				if (ev.type == EV_ABS) {
					if (ev.code == ABS_MT_SLOT && ev.value >= 0 && ev.value < 10) dev->slot = ev.value;
					else if (ev.code == ABS_MT_TRACKING_ID) {
						int s = dev->slot;
						if (ev.value >= 0) dev->tid[s] = ev.value;
						else if (dev->tid[s] != -1) {
							int x = dev->tx[s], y = dev->ty[s];
							int sp = dev->max_x > dev->min_x ? dev->max_x - dev->min_x + 1 : 0;
							int sn = dev->max_y > dev->min_y ? dev->max_y - dev->min_y + 1 : 0;
							if (sp > 0) x = (x - dev->min_x) * scr_w / sp;
							if (sn > 0) y = (y - dev->min_y) * scr_h / sn;
							cb({ InputEvent::TOUCH_UP, Key::UNKNOWN, 1, x, y });
							dev->tid[s] = -1;
						}
					} else if (ev.code == ABS_MT_POSITION_X) dev->tx[dev->slot] = ev.value;
					else if (ev.code == ABS_MT_POSITION_Y) dev->ty[dev->slot] = ev.value;
					else if (ev.code == ABS_X) dev->tx[dev->slot] = ev.value;
					else if (ev.code == ABS_Y) dev->ty[dev->slot] = ev.value;
				} else if (ev.type == EV_KEY && ev.code == BTN_TOUCH && ev.value == 0) {
					int x = dev->tx[0], y = dev->ty[0];
					int sp = dev->max_x > dev->min_x ? dev->max_x - dev->min_x + 1 : 0;
					int sn = dev->max_y > dev->min_y ? dev->max_y - dev->min_y + 1 : 0;
					if (sp > 0) x = (x - dev->min_x) * scr_w / sp;
					if (sn > 0) y = (y - dev->min_y) * scr_h / sn;
					cb({ InputEvent::TOUCH_UP, Key::UNKNOWN, 1, x, y });
				}
			} else if (ev.type == EV_KEY && ev.value != 2) {
				Key k = mapKey(ev.code);
				if (k != Key::UNKNOWN)
					cb({ ev.value ? InputEvent::PRESS : InputEvent::RELEASE, k, 0, 0, 0 });
			} else if (ev.type == EV_ABS && ev.value != 0) {
				// a pad whose d-pad is a hat (the RG DS's is GPIO keys; another pad may not be)
				if (ev.code == ABS_HAT0Y)
					cb({ InputEvent::PRESS, ev.value < 0 ? Key::UP : Key::DOWN, 0, 0, 0 });
				else if (ev.code == ABS_HAT0X)
					cb({ InputEvent::PRESS, ev.value < 0 ? Key::LEFT : Key::RIGHT, 0, 0, 0 });
			}
		}
	}
};

} // namespace banana

using banana::Input;
using banana::InputEvent;
using banana::Key;
#else
enum class Key { UP, DOWN, LEFT, RIGHT, A, B, X, Y, L, R, SELECT, START, UNKNOWN };
struct InputEvent {
	enum Type { PRESS, RELEASE, TOUCH_UP } type = PRESS;
	Key key = Key::UNKNOWN;
	int screen = 1;
	int x = 0, y = 0;
};
#endif

/* ---- palette: the menu's dark palette (ui/src/settings_pal.cpp) ---- */
static uint32_t C_INK = 0xf1ede2, C_MUTED = 0xa39d8e, C_LINE = 0x8a8374, C_EDGE = 0xe8e2d3;
static uint32_t C_NAVY = 0xfff6dc, C_RED = 0xff3b4a;
static uint32_t C_BG = 0x17161c, C_FRAME = 0x0b0a0d, C_BAND = 0x2e2b33;
static uint32_t C_PANEL_BAND = 0x3a3540, C_PANEL = 0x17161c, C_PANEL_LOW = 0x0b0a0d;
static uint32_t C_CHIP_BAND = 0x2e2b33, C_CHIP = 0x121117;
static uint32_t C_BUBBLE_BAND = 0x38333b, C_BUBBLE = 0x191820, C_BUBBLE_LOW = 0x0f0e13;
static uint32_t C_TRACK = 0x100f14, C_METER = 0x15141a, C_RULE = 0x45403d, C_BRAND = 0x262219;
static uint32_t C_KBD = 0xf1ede2, C_KBD_INK = 0x17161c;
static uint32_t C_FAV_BAND = 0x5a2430, C_FAV = 0x2a1016;

struct Accent {
	uint32_t base, light, dark, band, low;
};
static const Accent ACC_YELLOW = { 0xf0b429, 0xffe68a, 0x8a5a00, 0xffcf5c, 0xc98f12 };
static const Accent ACC_BLUE = { 0x4a9fe0, 0xb7e1ff, 0x0f3f66, 0x7cc0f2, 0x2f7fc0 };
static const Accent ACC_RED = { 0xe8574d, 0xffb8b0, 0x7a1a14, 0xf58a80, 0xc23b32 };
static const Accent ACC_GREEN = { 0x56bf6b, 0xbff0c8, 0x1d5a2b, 0x86d896, 0x3d9a52 };
static const Accent ACC_PURPLE = { 0xa07ae6, 0xddd0ff, 0x43266e, 0xbfa4f2, 0x7f58c4 };
static const Accent ACC_PINK = { 0xec6fa8, 0xffc6e0, 0x7a1f4a, 0xf59cc4, 0xc9508a };

static Accent gAccent = ACC_YELLOW;
static uint32_t gSheetFill = 0x5f4a1f;

static uint32_t mixColor(uint32_t a, double p, uint32_t b)
{
	int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
	int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
	int r = (int)std::lround(ar * p + br * (1 - p));
	int g = (int)std::lround(ag * p + bg * (1 - p));
	int bl = (int)std::lround(ab * p + bb * (1 - p));
	return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
}

/* ---- text: the baked Pixelify atlas ---- */
static const AFFont *pickFont(bool medium, int px)
{
	const AFFont *arr = medium ? AFS_medium : AFS_regular;
	int best = 0, bestd = 1 << 30;
	for (int i = 0; i < AF_COUNT; i++) {
		int d = arr[i].px > px ? arr[i].px - px : px - arr[i].px;
		if (d < bestd) {
			bestd = d;
			best = i;
		}
	}
	return &arr[best];
}

static const AFGlyph *findGlyph(const AFFont *f, uint32_t cp)
{
	int lo = 0, hi = f->n - 1;
	while (lo <= hi) {
		int mid = (lo + hi) / 2;
		if (f->g[mid].cp == cp) return &f->g[mid];
		if (f->g[mid].cp < cp) lo = mid + 1;
		else hi = mid - 1;
	}
	return nullptr;
}

static void utf8Decode(const std::string &s, std::vector<uint32_t> &out)
{
	out.clear();
	size_t i = 0;
	while (i < s.size()) {
		unsigned char c = (unsigned char)s[i++];
		uint32_t cp = '?';
		if (c < 0x80) cp = c;
		else if ((c & 0xE0) == 0xC0 && i < s.size()) {
			cp = ((c & 0x1F) << 6) | (s[i++] & 0x3F);
		} else if ((c & 0xF0) == 0xE0 && i + 1 < s.size()) {
			cp = ((c & 0x0F) << 12) | ((s[i] & 0x3F) << 6) | (s[i + 1] & 0x3F);
			i += 2;
		} else if ((c & 0xF8) == 0xF0 && i + 2 < s.size()) {
			cp = ((c & 0x07) << 18) | ((s[i] & 0x3F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F);
			i += 3;
		}
		out.push_back(cp);
	}
}

static uint32_t upperCp(uint32_t cp)
{
	if (cp >= 'a' && cp <= 'z') return cp - 32;
	if (cp >= 0xE0 && cp <= 0xFE && cp != 0xF7) return cp - 0x20;
	if (cp == 0xFF) return 0x178;
	return cp;
}

/* ---- canvas: the drawing primitive the menu is built from ---- */
struct BoxStyle {
	uint32_t fill = 0;
	int r = 0;
	uint32_t border = 0;
	int borderW = 0;
	uint32_t bandTop = 0;
	int bandTopH = 0;
	uint32_t bandBot = 0;
	int bandBotH = 0;
	uint32_t insetTop = 0;
	int insetTopH = 0;
	uint32_t insetBot = 0;
	int insetBotH = 0;
	bool dither = false;
	uint32_t shadow = 0;
	int shadowDx = 0, shadowDy = 0, shadowA = 0;
};

class Canvas {
public:
	int w = 640, h = 480;
	float s = 1.0f;
	uint32_t *px = nullptr;

	int U(int v) const { return (int)std::lround(v * s); }

	inline void put(int x, int y, uint32_t c)
	{
		if (x >= 0 && y >= 0 && x < w && y < h) px[(size_t)y * w + x] = c;
	}

	inline void blend(int x, int y, uint32_t c, int a)
	{
		if (x < 0 || y < 0 || x >= w || y >= h || a <= 0) return;
		uint32_t *p = &px[(size_t)y * w + x];
		if (a >= 255) {
			*p = c;
			return;
		}
		uint32_t d = *p;
		int r = (((c >> 16) & 255) * a + ((d >> 16) & 255) * (255 - a)) / 255;
		int g = (((c >> 8) & 255) * a + ((d >> 8) & 255) * (255 - a)) / 255;
		int b = ((c & 255) * a + (d & 255) * (255 - a)) / 255;
		*p = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
	}

	void clear(uint32_t c)
	{
		for (int i = 0; i < w * h; i++) px[i] = c;
	}

	void fill(int x, int y, int ww, int hh, uint32_t c, int a = 255)
	{
		int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
		int x1 = x + ww > w ? w : x + ww, y1 = y + hh > h ? h : y + hh;
		for (int yy = y0; yy < y1; yy++)
			for (int xx = x0; xx < x1; xx++) blend(xx, yy, c, a);
	}

	static int rowInset(int dy, int hh, int r)
	{
		if (r <= 0) return 0;
		if (dy >= r && dy < hh - r) return 0;
		double cy = dy < r ? (double)r - 0.5 - dy : (double)dy - (hh - r) + 0.5;
		double d = (double)r * r - cy * cy;
		if (d < 0) d = 0;
		double in = (double)r - std::sqrt(d);
		int v = (int)std::floor(in + 0.5);
		return v < 0 ? 0 : v;
	}

	void fillRound(int x, int y, int ww, int hh, int r, uint32_t c, int a = 255)
	{
		if (r > hh / 2) r = hh / 2;
		if (r > ww / 2) r = ww / 2;
		for (int dy = 0; dy < hh; dy++) {
			int in = rowInset(dy, hh, r);
			fill(x + in, y + dy, ww - 2 * in, 1, c, a);
		}
	}

	void fillRoundBand(int x, int y, int ww, int hh, int r, int from, int to, uint32_t c, int a = 255)
	{
		if (r > hh / 2) r = hh / 2;
		if (r > ww / 2) r = ww / 2;
		if (from < 0) from = 0;
		if (to > hh) to = hh;
		for (int dy = from; dy < to; dy++) {
			int in = rowInset(dy, hh, r);
			fill(x + in, y + dy, ww - 2 * in, 1, c, a);
		}
	}

	void fillRoundRing(int x, int y, int ww, int hh, int r, int b, uint32_t c, int a = 255)
	{
		if (r > hh / 2) r = hh / 2;
		if (r > ww / 2) r = ww / 2;
		for (int dy = 0; dy < hh; dy++) {
			int in = rowInset(dy, hh, r);
			if (dy < b || dy >= hh - b) {
				fill(x + in, y + dy, ww - 2 * in, 1, c, a);
			} else {
				fill(x + in, y + dy, b, 1, c, a);
				fill(x + ww - in - b, y + dy, b, 1, c, a);
			}
		}
	}

	bool insideRound(int x, int y, int rx, int ry, int rw, int rh, int r) const
	{
		if (x < rx || y < ry || x >= rx + rw || y >= ry + rh) return false;
		if (r <= 0) return true;
		int cx = x < rx + r ? rx + r : (x >= rx + rw - r ? rx + rw - r : x);
		int cy = y < ry + r ? ry + r : (y >= ry + rh - r ? ry + rh - r : y);
		int dx = x - cx, dy = y - cy;
		return dx * dx + dy * dy <= r * r;
	}

	void box(int x, int y, int ww, int hh, const BoxStyle &st)
	{
		int X = U(x), Y = U(y), W = U(ww), H = U(hh), R = U(st.r);
		if (st.shadowA > 0)
			fillRound(X + U(st.shadowDx), Y + U(st.shadowDy), W, H, R, st.shadow, st.shadowA);
		int b = U(st.borderW);
		int ix = X + b, iy = Y + b, iw = W - 2 * b, ih = H - 2 * b, ir = R - b;
		if (iw > 0 && ih > 0) {
			if (st.fill) fillRound(ix, iy, iw, ih, ir < 0 ? 0 : ir, st.fill);
			if (st.bandTopH > 0 && st.bandTop)
				fillRoundBand(ix, iy, iw, ih, ir < 0 ? 0 : ir, 0, U(st.bandTopH), st.bandTop);
			if (st.bandBotH > 0 && st.bandBot)
				fillRoundBand(ix, iy, iw, ih, ir < 0 ? 0 : ir, ih - U(st.bandBotH), ih, st.bandBot);
			if (st.dither && st.fill) {
				int step = (int)std::lround(s);
				if (step < 1) step = 1;
				for (int yy = iy; yy < iy + ih; yy++) {
					for (int xx = ix; xx < ix + iw; xx++) {
						if (!insideRound(xx, yy, ix, iy, iw, ih, ir)) continue;
						int u = ((xx - ix) / step) % 4, v = ((yy - iy) / step) % 4;
						uint32_t dot = gLight ? 0x3a2e14u : 0xffffffu;
						if (u == 0 && v == 0) blend(xx, yy, dot, gLight ? 20 : 36);
						else if (u == 2 && v == 2) blend(xx, yy, dot, gLight ? 10 : 18);
					}
				}
			}
			if (st.insetTopH > 0 && st.insetTop)
				fillRoundBand(ix, iy, iw, ih, ir < 0 ? 0 : ir, 0, U(st.insetTopH), st.insetTop, 26);
			if (st.insetBotH > 0 && st.insetBot)
				fillRoundBand(ix, iy, iw, ih, ir < 0 ? 0 : ir, ih - U(st.insetBotH), ih, st.insetBot, 90);
		}
		if (b > 0 && st.border) fillRoundRing(X, Y, W, H, R, b, st.border);
	}

	int textWidth(const std::string &str, int px, bool medium, float ls, bool up)
	{
		std::vector<uint32_t> cps;
		utf8Decode(str, cps);
		const AFFont *f = pickFont(medium, U(px));
		int total = 0, n = 0;
		for (auto cp : cps) {
			if (up) cp = upperCp(cp);
			const AFGlyph *g = findGlyph(f, cp);
			if (!g) g = findGlyph(f, '?');
			total += g ? g->adv : U(px) / 2;
			n++;
		}
		total += U(ls) * (n > 0 ? n - 1 : 0);
		return total;
	}

	/* y is the top of the line (the ascender line). Returns the width in CSS units. */
	int text(const std::string &str, int x, int y, int px, uint32_t color, bool medium = false,
	         int align = 0, int maxw = 0, float ls = 0, bool up = false)
	{
		std::vector<uint32_t> cps;
		utf8Decode(str, cps);
		if (up) {
			for (auto &cp : cps) cp = upperCp(cp);
		}
		const AFFont *f = pickFont(medium, U(px));
		int lsDev = (int)std::lround(ls * s);
		auto widthOf = [&](const std::vector<uint32_t> &v) {
			int t = 0;
			for (size_t i = 0; i < v.size(); i++) {
				const AFGlyph *g = findGlyph(f, v[i]);
				if (!g) g = findGlyph(f, '?');
				t += g ? g->adv : U(px) / 2;
				if (i + 1 < v.size()) t += lsDev;
			}
			return t;
		};
		int lim = maxw > 0 ? U(maxw) : 0;
		if (lim > 0 && widthOf(cps) > lim) {
			while (!cps.empty() && widthOf(cps) > lim) cps.pop_back();
			while (!cps.empty() && cps.back() == ' ') cps.pop_back();
			uint32_t ell = 0x2026;
			cps.push_back(ell);
			while (cps.size() > 1 && widthOf(cps) > lim) {
				cps.erase(cps.end() - 2);
			}
		}
		int tw = widthOf(cps);
		int x0 = U(x);
		if (align == 1) x0 -= tw / 2;
		else if (align == 2) x0 -= tw;
		int y0 = U(y);
		int pen = x0;
		for (size_t i = 0; i < cps.size(); i++) {
			const AFGlyph *g = findGlyph(f, cps[i]);
			if (!g) g = findGlyph(f, '?');
			if (!g) continue;
			if (g->w > 0) {
				int stride = (g->w + 7) / 8;
				for (int row = 0; row < g->h; row++) {
					for (int col = 0; col < g->w; col++) {
						if (f->bits[g->off + row * stride + col / 8] & (0x80 >> (col % 8)))
							blend(pen + g->ox + col, y0 + g->oy + row, color, 255);
					}
				}
			}
			pen += g->adv;
			if (i + 1 < cps.size()) pen += lsDev;
		}
		return (int)std::lround((double)tw / s);
	}

	void tri(int x0, int y0, int x1, int y1, int x2, int y2, uint32_t c, int a = 255)
	{
		int X0 = U(x0), Y0 = U(y0), X1 = U(x1), Y1 = U(y1), X2 = U(x2), Y2 = U(y2);
		int minx = std::min(X0, std::min(X1, X2)), maxx = std::max(X0, std::max(X1, X2));
		int miny = std::min(Y0, std::min(Y1, Y2)), maxy = std::max(Y0, std::max(Y1, Y2));
		double d = (double)(Y1 - Y2) * (X0 - X2) + (double)(X2 - X1) * (Y0 - Y2);
		if (std::fabs(d) < 0.0001) return;
		for (int y = miny; y <= maxy; y++) {
			for (int x = minx; x <= maxx; x++) {
				double a0 = ((double)(Y1 - Y2) * (x - X2) + (double)(X2 - X1) * (y - Y2)) / d;
				double b0 = ((double)(Y2 - Y0) * (x - X2) + (double)(X0 - X2) * (y - Y2)) / d;
				double c0 = 1 - a0 - b0;
				if (a0 >= -0.001 && b0 >= -0.001 && c0 >= -0.001) blend(x, y, c, a);
			}
		}
	}
};

/* ---- date/time helpers ---- */
static long long nowSecs() { return (long long)time(nullptr); }

static long long nowMs()
{
	using namespace std::chrono;
	return (long long)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static time_t dayStart(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	tm.tm_hour = 0;
	tm.tm_min = 0;
	tm.tm_sec = 0;
	tm.tm_isdst = -1;
	return mktime(&tm);
}

static std::string fmtDuration(long long secs)
{
	if (secs < 0) secs = 0;
	if (secs < 60) return "<1m";
	long long m = secs / 60;
	if (m < 60) return std::to_string((long long)m) + "m";
	long long hh = m / 60, mm = m % 60;
	char buf[32];
	snprintf(buf, sizeof(buf), "%lldh %02lldm", hh, mm);
	return buf;
}

static std::string fmtClock(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	char buf[16];
	snprintf(buf, sizeof(buf), "%02d:%02d", tm.tm_hour, tm.tm_min);
	return buf;
}

static std::string fmtDateShort(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	char buf[16];
	snprintf(buf, sizeof(buf), "%02d/%02d", tm.tm_mon + 1, tm.tm_mday);
	return buf;
}

static const char *MONTHS[] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
static const char *WEEKDAYS[] = { "SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY" };

static std::string fmtDateLong(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	char buf[32];
	snprintf(buf, sizeof(buf), "%02d %s", tm.tm_mday, MONTHS[tm.tm_mon]);
	return buf;
}

static std::string fmtWeekday(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	return WEEKDAYS[tm.tm_wday];
}

static std::string fmtDateNumeric(time_t t)
{
	struct tm tm;
	localTime(t, &tm);
	char buf[16];
	snprintf(buf, sizeof(buf), "%02d.%02d.%04d", tm.tm_mday, tm.tm_mon + 1, tm.tm_year + 1900);
	return buf;
}

static std::string upperStr(const std::string &s)
{
	std::string r = s;
	for (auto &c : r) c = (char)std::toupper((unsigned char)c);
	return r;
}

static std::string trimStr(const std::string &s)
{
	size_t a = 0, b = s.size();
	while (a < b && (unsigned char)s[a] <= ' ') a++;
	while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
	return s.substr(a, b - a);
}

static BoxStyle sheetStyle()
{
	BoxStyle b;
	b.fill = gSheetFill;
	b.r = 18;
	b.border = C_EDGE;
	b.borderW = 3;
	b.dither = true;
	b.insetTop = 0xffffff;
	b.insetTopH = 6;
	b.insetBot = 0x000000;
	b.insetBotH = 8;
	b.shadow = 0x000000;
	b.shadowDx = 4;
	b.shadowDy = 4;
	b.shadowA = 115;
	return b;
}

static BoxStyle cardStyle(bool sel)
{
	BoxStyle b;
	b.r = 12;
	b.fill = sel ? mixColor(gAccent.base, 0.16, C_PANEL) : C_PANEL;
	b.bandTop = C_PANEL_BAND;
	b.bandTopH = 6;
	b.border = sel ? C_EDGE : C_LINE;
	b.borderW = 3;
	if (!sel) {
		b.insetBot = C_PANEL_LOW;
		b.insetBotH = 4;
	}
	b.shadow = 0x000000;
	b.shadowDx = 3;
	b.shadowDy = 3;
	b.shadowA = 217;
	return b;
}

static BoxStyle chipStyle(bool on)
{
	BoxStyle b;
	b.r = 8;
	b.fill = on ? gAccent.base : C_CHIP;
	b.border = on ? gAccent.light : mixColor(C_LINE, 0.9, C_BG);
	b.borderW = 2;
	if (!on) {
		b.bandTop = C_CHIP_BAND;
		b.bandTopH = 6;
	}
	b.shadow = 0x000000;
	b.shadowDx = 2;
	b.shadowDy = 2;
	b.shadowA = 204;
	return b;
}

static BoxStyle bubbleStyle()
{
	BoxStyle b;
	b.r = 12;
	b.fill = C_BUBBLE;
	b.border = C_LINE;
	b.borderW = 3;
	b.bandTop = C_BUBBLE_BAND;
	b.bandTopH = 10;
	b.insetBot = C_BUBBLE_LOW;
	b.insetBotH = 6;
	b.shadow = 0x000000;
	b.shadowDx = 4;
	b.shadowDy = 4;
	b.shadowA = 229;
	return b;
}

static BoxStyle faceStyle(int kind)
{
	BoxStyle b;
	b.r = 10;
	b.borderW = 3;
	b.border = kind == 1 ? C_RED : C_EDGE;
	b.fill = kind == 1 ? C_FAV : C_PANEL;
	b.bandTop = kind == 1 ? C_FAV_BAND : C_BUBBLE_BAND;
	b.bandTopH = 8;
	b.insetBot = C_PANEL_LOW;
	b.insetBotH = 4;
	b.shadow = 0x000000;
	b.shadowDx = 3;
	b.shadowDy = 3;
	b.shadowA = 229;
	return b;
}

static BoxStyle keyStyle()
{
	BoxStyle b;
	b.r = 4;
	b.fill = C_KBD;
	return b;
}


struct Power {
	int pct = -1;
	bool charging = false;
};

static Power readPower()
{
	Power p;
#ifdef _WIN32
	return p;
#else
	DIR *d = opendir("/sys/class/power_supply");
	if (!d) return p;
	struct dirent *e;
	while ((e = readdir(d)) != nullptr)
	{
		if (e->d_name[0] == '.') continue;
		std::string base = std::string("/sys/class/power_supply/") + e->d_name;
		int cap = -1;
		{
			std::ifstream f((base + "/capacity").c_str());
			if (f) f >> cap;
		}
		if (cap < 0) continue;
		p.pct = cap;
		std::ifstream st((base + "/status").c_str());
		if (st)
		{
			std::string s;
			st >> s;
			if (s == "Charging" || s == "Full") p.charging = true;
		}
		break;
	}
	closedir(d);
	return p;
#endif
}

static bool readOnline()
{
#ifdef _WIN32
	return true;
#else
	for (const char *n : { "wlan0", "eth0" })
	{
		std::ifstream f((std::string("/sys/class/net/") + n + "/operstate").c_str());
		std::string s;
		if (f >> s) return s == "up";
	}
	return true;
#endif
}

/* ---- settings, looks and systems ------------------------------------------------------------------------------- */

static std::string lowerStr(std::string s)
{
	for (auto &c : s) c = (char)std::tolower((unsigned char)c);
	return s;
}

static bool fileExists(const std::string &p)
{
	if (p.empty()) return false;
	std::error_code ec;
	return std::filesystem::exists(std::filesystem::path(p), ec);
}

static bool dirExists(const std::string &p)
{
	if (p.empty()) return false;
	std::error_code ec;
	return std::filesystem::is_directory(std::filesystem::path(p), ec);
}

static std::string trimLine(const std::string &s)
{
	size_t a = 0, b = s.size();
	while (a < b && (unsigned char)s[a] <= ' ') a++;
	while (b > a && (unsigned char)s[b - 1] <= ' ') b--;
	return s.substr(a, b - a);
}

struct Settings {
	std::string accent = "yellow";
	std::string timezone;
	std::string dsCartArt = "box";	// box | icon
	std::string clock = "24h";		// 24h | 12h
	std::string theme = "dark";		// the menu's dark/light palette; a user theme's own colours are not read
	std::map<std::string, std::string> shelf;	// settings.conf's shelf.<id>
	std::set<std::string> hidden;	// the Store's hidden-systems
	bool iconCart() const { return dsCartArt == "icon"; }
	bool twelveHour() const { return clock == "12h"; }
};

static Settings loadSettings(const std::string &root)
{
	Settings s;
	std::ifstream f((root + "/banana/settings.conf").c_str());
	std::string line;
	while (std::getline(f, line))
	{
		line = trimLine(line);
		if (line.empty() || line[0] == '#') continue;
		size_t eq = line.find('=');
		if (eq == std::string::npos) continue;
		std::string key = trimLine(line.substr(0, eq)), v = trimLine(line.substr(eq + 1));
		if (key == "accent") s.accent = v;
		else if (key == "timezone") s.timezone = v;
		else if (key == "ds_cart_art") s.dsCartArt = v == "icon" ? "icon" : "box";
		else if (key == "clock") s.clock = v == "12h" ? "12h" : "24h";
		else if (key == "theme") s.theme = v;
		else if (key.compare(0, 6, "shelf.") == 0 && key.size() > 6) s.shelf[key.substr(6)] = v;
	}
	std::ifstream h((root + "/store/hidden-systems").c_str());
	while (std::getline(h, line))
	{
		line = trimLine(line);
		if (!line.empty() && line[0] != '#') s.hidden.insert(lowerStr(line));
	}
	return s;
}

static bool applyAccent(const std::string &name)
{
	if (name == "yellow") gAccent = ACC_YELLOW;
	else if (name == "blue") gAccent = ACC_BLUE;
	else if (name == "red") gAccent = ACC_RED;
	else if (name == "green") gAccent = ACC_GREEN;
	else if (name == "purple") gAccent = ACC_PURPLE;
	else if (name == "pink") gAccent = ACC_PINK;
	else return false;
	return true;
}

/* the menu's two palettes (ui/src/settings_pal.cpp; the light values are the menu's own). The app follows
 * Settings > Display & sound > Theme: dark is the default, light is the paper one. A user theme's own colours
 * are not read (as in Activity): its accent and system looks are. */
static void applyTheme(const std::string &theme)
{
	gLight = theme == "light";
	if (!gLight)
	{
		C_INK = 0xf1ede2; C_MUTED = 0xa39d8e; C_LINE = 0x8a8374; C_EDGE = 0xe8e2d3;
		C_NAVY = 0xfff6dc; C_RED = 0xff3b4a;
		C_BG = 0x17161c; C_FRAME = 0x0b0a0d; C_BAND = 0x2e2b33;
		C_PANEL_BAND = 0x3a3540; C_PANEL = 0x17161c; C_PANEL_LOW = 0x0b0a0d;
		C_CHIP_BAND = 0x2e2b33; C_CHIP = 0x121117;
		C_BUBBLE_BAND = 0x38333b; C_BUBBLE = 0x191820; C_BUBBLE_LOW = 0x0f0e13;
		C_TRACK = 0x100f14; C_METER = 0x15141a; C_RULE = 0x45403d; C_BRAND = 0x262219;
		C_KBD = 0xf1ede2; C_KBD_INK = 0x17161c;
		C_FAV_BAND = 0x5a2430; C_FAV = 0x2a1016;
	}
	else
	{
		C_INK = 0x2a2620; C_MUTED = 0x6b6252; C_LINE = 0xa69d8c; C_EDGE = 0x3a342c;
		C_NAVY = 0x2a2620; C_RED = 0xe23b4a;
		C_BG = 0xf3efe6; C_FRAME = 0xd4ccbd; C_BAND = 0xfdfcf9;
		C_PANEL_BAND = 0xffffff; C_PANEL = 0xf6f2ea; C_PANEL_LOW = 0xd8d0c0;
		C_CHIP_BAND = 0xffffff; C_CHIP = 0xf6f2ea;
		C_BUBBLE_BAND = 0xffffff; C_BUBBLE = 0xfaf7f0; C_BUBBLE_LOW = 0xddd5c6;
		C_TRACK = 0xe6dfd0; C_METER = 0xe3dccd; C_RULE = 0xd6cfc0; C_BRAND = 0x262219;
		C_KBD = 0x3a342c; C_KBD_INK = 0xf2f6fa;
		C_FAV_BAND = 0xf2b8bb; C_FAV = 0xf7d7d8;
	}
	// the sheet: 34% of the accent over the dark ink, or 20% over the light muted (the menu's tints)
	gSheetFill = gLight ? mixColor(gAccent.base, 0.20, 0xa39d8e) : mixColor(gAccent.base, 0.34, 0x15141a);
}

static void drawBase(Canvas &c)
{
	c.clear(C_BG);
	int step = (int)std::lround(c.s);
	if (step < 1) step = 1;
	uint32_t dot = gLight ? 0x3a2e14 : 0xffffff;
	for (int y = 0; y < c.h; y++)
		for (int x = 0; x < c.w; x++)
		{
			int u = (x / step) % 4, v = (y / step) % 4;
			if (u == 0 && v == 0) c.blend(x, y, dot, gLight ? 20 : 36);
			else if (u == 2 && v == 2) c.blend(x, y, dot, gLight ? 10 : 18);
		}
	c.fillRoundRing(0, 0, c.w, c.h, c.U(2), c.U(4), C_FRAME);
	c.fill(c.U(4), c.U(4), c.w - c.U(8), c.U(8), C_BAND, 128);
	c.fill(c.U(4), c.U(12), c.w - c.U(8), 1, 0xffffff, 20);
}

#ifndef _WIN32
static volatile sig_atomic_t gQuit = 0;
static void onSignal(int) { gQuit = 1; }
#endif
static bool writePPM(const std::string &path, const Canvas &c)
{
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) return false;
	fprintf(f, "P6\n%d %d\n255\n", c.w, c.h);
	for (int i = 0; i < c.w * c.h; i++)
	{
		uint32_t v = c.px[i];
		unsigned char rgb[3] = { (unsigned char)((v >> 16) & 255), (unsigned char)((v >> 8) & 255), (unsigned char)(v & 255) };
		fwrite(rgb, 1, 3, f);
	}
	fclose(f);
	return true;
}

