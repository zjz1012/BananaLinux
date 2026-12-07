"""不开显示、只跑 pugwash 启动时那段 HarbourMaster 初始化，验证不会再因为网络超时崩掉。"""

import contextlib
import pathlib
import sys
import time

sys.path.insert(0, "/data/roms/ports/PortMaster/exlibs")
sys.path.insert(0, "/data/roms/ports/PortMaster/pylibs")

from harbourmaster import HarbourMaster


class Cb:
    def message(self, text):
        print("  msg:", str(text)[:100])

    def message_box(self, text):
        print("  BOX:", str(text)[:160])

    def progress(self, *a, **k):
        pass

    def enable_messages(self, *a, **k):
        return contextlib.nullcontext()

    def enable_cancellable(self, *a, **k):
        return contextlib.nullcontext()


config = {
    "quiet": True, "no-check": False, "debug": False, "no-colour": True,
    "force-colour": False, "no-log": True, "help": False, "offline": False,
    "no-harbour": False,
}

temp = pathlib.Path("/tmp/pm-temp")
temp.mkdir(exist_ok=True)

t = time.time()
hm = HarbourMaster(config, temp_dir=temp, callback=Cb())
print("HarbourMaster OK in %.1fs" % (time.time() - t))

total = 0
for prefix, src in hm.sources.items():
    n = len(getattr(src, "ports", []) or [])
    total += n
    print("  %-10s %-28s %5d ports" % (prefix, str(getattr(src, "name", "?"))[:28], n))
print("ports total:", total)
