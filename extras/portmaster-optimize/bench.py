import time
import requests

URLS = {
    "ghfast": "https://ghfast.top/https://github.com/PortsMaster/PortMaster-Info/raw/main/ports_info.json",
    "jsdelivr": "https://cdn.jsdelivr.net/gh/PortsMaster/PortMaster-Info@main/ports_info.json",
    "raw-ip": "https://raw.githubusercontent.com/PortsMaster/PortMaster-Info/main/ports_info.json",
    "ghproxy": "https://gh-proxy.com/https://github.com/PortsMaster/PortMaster-Info/raw/main/ports_info.json",
}

for name, url in URLS.items():
    if name == "raw-ip":
        import socket
        orig = socket.getaddrinfo

        def patched(host, port, *a, **k):
            if host == "raw.githubusercontent.com":
                host = "185.199.108.133"
            return orig(host, port, *a, **k)

        socket.getaddrinfo = patched
    for i in range(2):
        t = time.time()
        try:
            r = requests.get(url, timeout=25)
            print("%-9s #%d %s %6d B %5.1fs %5.0f KB/s" % (
                name, i, r.status_code, len(r.content), time.time() - t, len(r.content) / 1024 / max(time.time() - t, 0.01)))
        except Exception as e:
            print("%-9s #%d FAIL %r" % (name, i, e))
    if name == "raw-ip":
        socket.getaddrinfo = orig
