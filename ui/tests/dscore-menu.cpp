#include <cassert>
#include <cstdlib>
#include <unistd.h>
#include <sys/stat.h>
#include <linux/input.h>
#include <fcntl.h>
#include <cstdarg>
#include <cstdint>
#include <vector>
#include <cstdio>
#include <sys/ioctl.h>
#include <algorithm>
extern "C" void rgds_present_canvas(int, uint32_t*, int, int, int);

// Simulate the input device capability query on a temporary FIFO.
extern "C" int __wrap_ioctl(int, unsigned long req, ...) {
    assert(req == EVIOCGBIT(EV_KEY, KEY_MAX / 8 + 1));
    va_list args;
    va_start(args, req);
    auto keys = va_arg(args, unsigned char*);
    va_end(args);
    keys[BTN_Z / 8] |= 1u << (BTN_Z % 8);
    return KEY_MAX / 8 + 1;
}

int main() {
    setenv("RGDS_CONTROL_FILE", "ctrl", 1);
    setenv("RGDS_OVERLAY_FILE", "overlay", 1);
    assert(mkdir("inputs", 0700) == 0);
    assert(mkfifo("inputs/event0", 0600) == 0);
    int fd = ::open("inputs/event0", O_RDWR);
    auto key = [&](int k, int v) {
        input_event e{};
        e.type = EV_KEY;
        e.code = k;
        e.value = v;
        assert(write(fd, &e, sizeof e) == sizeof e);
    };
    auto check = [](bool expected) {
        auto paused = [] { return access("ctrl.blocked", F_OK) == 0; };
        usleep(85000);
        for (int i = 0; i < 100 && paused() != expected; ++i) usleep(10000);
        assert(paused() == expected);
    };
    std::vector<uint32_t> frame(1024 * 768);
    rgds_present_canvas(0, frame.data(), 640, 480, 640);
    check(false);
    key(BTN_Z, 0); // orphan release
    key(BTN_Z, 1);
    key(BTN_Z, 2); // repeat
    check(false);
    key(BTN_Z, 0);
    check(true);
    for (int w : {640, 1024}) {
        rgds_present_canvas(1, frame.data(), w, w * 3 / 4, w);
        assert(frame[w * 100 + 120] == 0);
        rgds_present_canvas(0, frame.data(), w, w * 3 / 4, w);
        assert(frame[w * 100 + 120] != 0);
        std::fill(frame.begin(), frame.end(), 0);
    }
    key(BTN_Z, 1);
    key(BTN_Z, 0);
    check(false);
    key(BTN_Z, 1);
    key(BTN_TL, 1);
    key(BTN_Z, 0);
    check(false);
    close(::open("ctrl.game-menu", O_CREAT | O_WRONLY, 0600));
    check(true);
    key(BTN_SOUTH, 1);
    check(false);
    key(BTN_Z, 1);
    key(BTN_Z, 0);
    check(true);
    key(BTN_EAST, 1);
    check(false);
    close(fd);
    puts("DSCore menu OK");
}
