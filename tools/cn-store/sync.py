"""Propose upstream Store changes in a clean China Edition checkout. No pushes."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

UPSTREAM = "https://github.com/Bananalinux/BananaLinux.git"
# The first comparison starts with the reviewed China Edition catalog of 2026-12-21.
INITIAL = "4323ca9d7caeda0cf92d28e6c52359a2d1a19ada"
CFM = "cananafilemanager"
BFM = "bananafilemanager"
ABSENT = object()


def git(repo, *args):
    return subprocess.check_output(["git", "-C", str(repo), *args])


def index(doc):
    if doc.get("schema") != 1 or not doc["apps"]:
        raise ValueError("Unsupported or empty catalog")
    result = {}
    for app in doc["apps"]:
        key = app["id"]
        if not re.fullmatch("[a-z0-9_-]+", key) or key in result:
            raise ValueError("Invalid or duplicate app ID")
        result[key] = app
    return result


def same_app_upgrade(local, remote):
    """China Edition may have already imported an earlier upstream release."""
    if not isinstance(local, dict) or not isinstance(remote, dict):
        return False
    if {**local, "release": None} != {**remote, "release": None}:
        return False
    versions, templates = [], []
    for app in (local, remote):
        pin = app.get("release")
        if not isinstance(pin, dict) or set(pin) != {"url", "version", "sha256", "size"}:
            return False
        version = pin["version"]
        if not isinstance(version, str) or not re.fullmatch(r"\d+(?:\.\d+)+", version):
            return False
        prefix, sep, asset = pin["url"].partition("/releases/download/v" + version + "/")
        if not sep or not asset or "/" in asset:
            return False
        versions.append(tuple(map(int, version.split("."))))
        templates.append((prefix, asset.replace(version, "{version}")))
    return templates[0] == templates[1] and versions[1] > versions[0]


def merge(base, local, remote, key, report):
    if remote == base or local == remote:
        return local
    if base is ABSENT and "." not in key and same_app_upgrade(local, remote):
        report.append("同步已提前收录的应用版本 " + key)
        return remote
    if local == base:
        report.append("同步 " + key)
        return remote
    # A download URL and its checksum, size and version must stay together.
    if key.endswith(".release"):
        report.append("发布包冲突，保留国区配置 " + key)
        return local
    if all(isinstance(v, dict) for v in (base, local, remote)):
        out = local.copy()
        for field in sorted(base.keys() | remote.keys()):
            value = merge(base.get(field, ABSENT), local.get(field, ABSENT),
                          remote.get(field, ABSENT), key + "." + field, report)
            if value is ABSENT:
                out.pop(field, None)
            else:
                out[field] = value
        return out
    report.append("冲突，保留国区配置 " + key)
    return local


def media(app):
    if not app:
        return set()
    files = set()
    for name in [app.get("icon"), *app.get("screenshots", [])]:
        if not name or name.startswith("https://"):
            continue
        if not re.fullmatch(r"apps/" + app["id"] + r"/[a-zA-Z0-9_.-]+\.png", name):
            raise ValueError("Unexpected media path: " + name)
        files.add(name)
    return files


def images(repo, ref):
    result = {}
    for line in git(repo, "ls-tree", "-r", ref, "--", "store/apps").decode().splitlines():
        meta, path = line.split("\t", 1)
        mode, kind, oid = meta.split()
        if kind == "blob" and mode == "100644":
            result[path[6:]] = oid
    return result


def sync(root, repo, tip, apply):
    store = root / "store"
    marker = store / ".cn-upstream"
    base = marker.read_text().strip() if marker.exists() else INITIAL
    if not re.fullmatch("[0-9a-f]{40}", base):
        raise ValueError("Invalid baseline")
    if subprocess.call(["git", "-C", str(repo), "cat-file", "-e", base],
                       stderr=subprocess.DEVNULL):
        git(repo, "fetch", "--depth=1", "--filter=blob:none", "origin", base)
    path = store / "catalog.json"
    doc = json.loads(path.read_bytes())
    local = index(doc)
    if CFM not in local or BFM in local:
        raise ValueError("China Edition must contain CFM only")
    previous, upstream = [index(json.loads(git(repo, "show", ref + ":store/catalog.json")))
                          for ref in (base, tip)]
    old_images, new_images = images(repo, base), images(repo, tip)
    report, writes = [], {}
    merged = local.copy()
    for key in sorted((previous.keys() | upstream.keys()) - {CFM, BFM}):
        if key not in upstream:
            if key in local:
                report.append("上游已下架，保留国区条目供审核 " + key)
            continue
        if key not in local and key in previous:
            continue  # intentional China Edition exclusion
        app = merge(previous.get(key, ABSENT), local.get(key, ABSENT), upstream[key], key, report)
        merged[key] = app
        for name in sorted(media(app) & media(upstream[key])):
            dest = store / name
            if dest.resolve() != dest or not dest.is_relative_to(store):
                raise ValueError("Unsafe destination")
            before, now = old_images.get(name), new_images.get(name)
            if not now:
                raise ValueError("Missing upstream PNG: " + name)
            if before == now and dest.exists():
                continue
            blob = git(repo, "cat-file", "blob", now)
            if not blob.startswith(b"\x89PNG\r\n\x1a\n"):
                raise ValueError("Bad PNG: " + name)
            current = dest.read_bytes() if dest.exists() else None
            if current == blob:
                continue
            if current is not None and (not before or current != git(repo, "cat-file", "blob", before)):
                report.append("图片冲突，保留国区文件 " + name)
                continue
            writes[dest] = blob
            report.append("同步图片 " + name)
    if merged != local:
        doc["apps"] = list(merged.values())
        writes[path] = (json.dumps(doc, indent=2, ensure_ascii=False) + "\n").encode()
    for app in merged.values():
        for name in media(app):
            if store / name not in writes and not (store / name).is_file():
                raise ValueError("Missing PNG: " + name)
    if report:
        writes[marker] = (tip + "\n").encode()
    print("上游", tip, "对比基线", base)
    print("\n".join(report) or "没有需要同步的变更")
    with tempfile.TemporaryDirectory() as tmp:
        candidate = Path(tmp) / "catalog.json"
        candidate.write_bytes(writes.get(path, path.read_bytes()))
        subprocess.run(["python3", "-I", store / "check-catalog.py", candidate], check=True)
    if apply:
        for dest, data in writes.items():
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(data)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("checkout", type=Path)
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as repo:
        subprocess.run(["git", "clone", "--no-checkout", "--depth=1", "--branch=main",
                        "--filter=blob:none", UPSTREAM, repo], check=True)
        sync(args.checkout.resolve(), repo, git(repo, "rev-parse", "HEAD").decode().strip(), args.apply)
