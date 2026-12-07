"""BananaOS: 让 PortMaster 在 GitHub 直连不通的网络里也能用。

这个网络里 github.com 的 DNS 被污染成 20.6.7.17，直连一律 connect timeout；而 harbourmaster 的
fetch() 只 catch requests.exceptions.ConnectionError，ReadTimeout 漏到顶层会让 pugwash 直接退出
（表现就是启动画面闪一下回到主界面）。这里做两件事：

1. 把 github.com 的请求转发到镜像（/data/portmaster-fix/mirror.conf 里按行写，按顺序试；
   也可以用环境变量 BANANA_GH_MIRROR 覆盖）。
2. 把 requests 的所有异常统一成 ConnectionError，让原代码的 except 分支接得住。

只在 pugwash 进程里生效（PYTHONPATH 会传给子进程，别让别人的 python 也被改）。
不修改 PortMaster 自己的任何文件，所以它自我更新之后依然有效。
"""

import os
import sys

CORE_DIRS = ("/roms/ports/PortMaster", "/data/roms/ports/PortMaster")
CONF = "/data/portmaster-fix/mirror.conf"
LOG = "/data/portmaster-fix/mirror.log"
FALLBACK_MIRRORS = ["https://ghfast.top/", "https://gh-proxy.com/"]


def _log(msg):
    try:
        with open(LOG, "a", encoding="utf-8") as fh:
            fh.write(msg + "\n")
    except OSError:
        pass


def _mirrors():
    out = []
    env = (os.environ.get("BANANA_GH_MIRROR") or "").strip()
    if env:
        out.append(env)
    else:
        try:
            with open(CONF, encoding="utf-8") as fh:
                for line in fh:
                    line = line.split("#", 1)[0].strip()
                    if line:
                        out.append(line)
        except OSError:
            pass
        if not out:
            out = list(FALLBACK_MIRRORS)
    return [m if m.endswith("/") else m + "/" for m in out]


def _core():
    for p in CORE_DIRS:
        if os.path.isdir(os.path.join(p, "exlibs")):
            return p
    return None


def _wanted():
    exe = os.path.basename(sys.argv[0] or "")
    return exe == "pugwash" or os.environ.get("BANANA_PMFIX") == "1"


def _install():
    if not _wanted():
        return
    core = _core()
    if core is None:
        return
    sys.path.insert(0, os.path.join(core, "exlibs"))
    try:
        import requests
    except Exception as err:
        _log("requests 不可用: %r" % (err,))
        return

    mirrors = _mirrors()

    def targets(url):
        if not isinstance(url, str):
            return [url]
        if url.startswith("https://github.com/") or url.startswith("http://github.com/"):
            return [m + url for m in mirrors] + [url]
        return [url]

    original = requests.Session.request
    if getattr(original, "_banana_mirror", False):
        return

    def request(self, method, url, *args, **kwargs):
        last = None
        for target in targets(url):
            try:
                return original(self, method, target, *args, **kwargs)
            except requests.exceptions.RequestException as err:
                last = err
                _log("失败 %s: %s: %s" % (target, type(err).__name__, err))
        # 原代码只捕获 ConnectionError；别的异常会一路抛到顶层把菜单打死
        raise requests.exceptions.ConnectionError("%s: %s" % (type(last).__name__, last))

    request._banana_mirror = True
    requests.Session.request = request
    _log("---- 已启用镜像: %s" % ", ".join(mirrors))


_install()
