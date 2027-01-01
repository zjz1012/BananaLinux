#!/usr/bin/env python3
"""Run the shipped CN helper and XML updater on disposable card fixtures."""
import json
import os
from pathlib import Path
import runpy
import subprocess
import tempfile
import unittest
from unittest.mock import patch
from xml.etree import ElementTree as ET

LIB = Path(__file__).resolve().parents[2] / "system/rootfs/usr/libexec/banana"


class Card(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        root = Path(temp.name)
        self.data = root / "data"
        self.tiles = self.data / "store/tiles"
        self.conf = self.data / "banana"
        self.xml = self.tiles / "gamelist.xml"
        self.usr = root / "usr"
        self.share = self.usr / "share/banana"
        lib = self.usr / "libexec/banana"
        for path in (self.tiles, self.conf, lib, self.usr / "bin", self.share / "filemanager"):
            path.mkdir(parents=True)
        self.main = runpy.run_path(str(LIB / "cn-app"))["main"]
        g = self.main.__globals__
        self.g = g
        g.update(DATA=self.data, USR=self.usr, LIB=lib, SHARE=self.share, CONF=self.conf,
                 TILES=self.tiles, CFM=self.data / "store/apps/cananafilemanager")
        helper = lib / "cn-gamelist-sync"
        helper.write_text((LIB / helper.name).read_text().replace('"/data/', f'"{self.data}/').replace('"/usr/share/', f'"{self.usr}/share/'))
        helper.chmod(0o755)
        for app in g["APPS"]:
            for target in (lib / ("run-" + app), self.usr / "bin" / app):
                target.touch()
                target.chmod(0o755)
        for name in ("VERSION", "launch.sh", "menu.py", "start.sh", "stop.sh", "CananaFileManager.py"):
            (self.share / "filemanager" / name).write_text("bundled")

        (self.share / "filemanager/VERSION").write_text("1.1.9\n")

    def test_cfm_image_versions(self):
        api = runpy.run_path(str(LIB.parents[1] / "share/banana/filemanager/store.py"))["api_list"]
        g = api.__globals__
        rows = [dict(id=i, name=i, have="0.0.4", new="0.0.5", state="update")
                for i in ("easypsp", "easycast", "other")]
        g.update(_IMAGE_ROOT=str(self.share), _find_cli=lambda: "store", _catalog_map=dict,
                 _cli_list=lambda: (rows, {}, {}, 0, ""), _extras=lambda ids: [], _ports_list=list)
        self.assertEqual(json.loads(api()[2])["counts"]["updates"], 3)
        for name in ("easypsp", "easycast", "other"):
            folder = self.share / name
            folder.mkdir()
            (folder / "run.py").touch()
            (folder / "VERSION").write_text("0.0.5\n")
        result = json.loads(api()[2])
        self.assertEqual(result["counts"]["updates"], 1)
        for app in result["apps"][:2]:
            self.assertTrue(app["image_managed"])
            self.assertEqual((app["have"], app["new"], app["state"]), ("0.0.5", "", "installed"))
            for action in ("install", "update", "remove"):
                self.assertEqual(g["_run"]({"id": [app["id"]], "action": [action]})[0], 409)
        (self.share / "easypsp/VERSION").write_text("invalid")
        self.assertEqual(json.loads(api()[2])["apps"][0]["have"], "0.0.4")

    def test_cfm_catalog_builtin_needs_the_image_folder(self):
        api = runpy.run_path(str(LIB.parents[1] / "share/banana/filemanager/store.py"))["api_list"]
        g = api.__globals__
        missing = str(self.share / "no-easypsp")
        present = self.share / "easypsp"
        rows = [dict(id="easypsp", name="EasyPSP", have="0.0.4", new="0.0.5", state="update")]
        g.update(_IMAGE_ROOT=str(self.share), _find_cli=lambda: "store",
                 _catalog_map=lambda: {"easypsp": {"builtin": {"system": "easypsp", "dir": missing}}},
                 _cli_list=lambda: (rows, {}, {}, 0, ""), _extras=lambda ids: [], _ports_list=list)
        app = json.loads(api()[2])["apps"][0]
        self.assertFalse(app["builtin"])
        self.assertEqual((app["have"], app["new"], app["state"]), ("0.0.4", "0.0.5", "update"))
        present.mkdir()
        (present / "run.py").touch()
        (present / "VERSION").write_text("0.0.5\n")
        g["_catalog_map"] = lambda: {"easypsp": {"builtin": {"system": "easypsp", "dir": str(present)}}}
        app = json.loads(api()[2])["apps"][0]
        self.assertTrue(app["builtin"])
        self.assertTrue(app["image_managed"])
        self.assertEqual((app["have"], app["state"]), ("0.0.5", "installed"))

    def test_cfm_display_revision(self):
        self.main("add", "filemanager")
        (self.conf / ".cn-cfm-version").write_text("1.1.9")
        (self.share / "filemanager/store.py").write_text("patched")
        self.main("provision-cfm")
        installed = self.g["CFM"] / "store.py"
        self.assertEqual(installed.read_text(), "patched")
        installed.write_text("later")
        self.main("provision-cfm")
        self.assertEqual(installed.read_text(), "later")

    def test_boot_cfm(self):
        self.main("provision-cfm")
        tile = self.tiles / "CananaFileManager.sh"
        self.assertTrue(tile.exists())
        self.main("del", "filemanager")
        self.main("provision-cfm")
        (self.share / "filemanager/VERSION").write_text("1.2.0")
        self.main("provision-cfm")
        self.assertFalse(tile.exists())

    def test_boot_cfm_migration_retry(self):
        legacy = self.tiles / "FileManager.sh"
        legacy.write_bytes(self.g["LEGACY_FILE"])
        self.xml.write_text("<broken>")
        with self.assertRaises(subprocess.CalledProcessError):
            self.main("provision-cfm")
        self.assertTrue(legacy.exists())
        self.assertFalse((self.conf / ".cn-cfm-version").exists())
        self.xml.unlink()
        self.main("provision-cfm")
        self.assertFalse(legacy.exists())
        self.assertTrue((self.tiles / "CananaFileManager.sh").exists())

    def test_boot_cfm_preserves_store_upgrade(self):
        self.main("add", "filemanager")
        version = self.g["CFM"] / "VERSION"
        version.write_text("1.10.0")
        self.main("provision-cfm")
        self.assertEqual(version.read_text(), "1.10.0")

    def test_legacy_cfm_after_ota(self):
        app = self.data / "store/apps/cananafilemanager"
        script = (LIB / "run-filemanager").read_text().replace("/data/", f"{self.data}/")
        probe = self.usr / "bin/python3"
        probe.write_text('#!/bin/sh\nset -e\ntest -d "$XDG_CACHE_HOME"\ntouch "$CFM_DIR/menu.log" "$CFM_DIR/CananaFileManager.pid"\n')
        probe.chmod(0o755)
        env = dict(os.environ, PATH=f"{probe.parent}:{os.environ['PATH']}")
        subprocess.run(["sh", "-c", script], env=env, check=True)
        for name in ("menu.log", "CananaFileManager.pid"):
            self.assertTrue((app / "data" / name).is_file())
        (app / "launch.sh").write_text("echo installed\n")
        self.assertEqual(subprocess.check_output(["sh", "-c", script], env=env), b"installed\n")

    def test_cfm_upgrade_preserves_data(self):
        cfm = self.g["CFM"]
        (cfm / "data").mkdir(parents=True)
        (cfm / "data/settings").write_text("custom")
        (cfm / "VERSION").write_text("1.0.26")
        (cfm / "menu.py").write_text("old")
        self.main("add", "filemanager")
        self.assertEqual((cfm / "VERSION").read_text().strip(), "1.1.9")
        self.assertEqual((cfm / "menu.py").read_text(), "bundled")
        self.assertEqual((cfm / "data/settings").read_text(), "custom")

    def test_install_update_remove(self):
        self.xml.write_text("<gameList><game><path>./Store.sh</path></game></gameList>")
        for action in ("add", "add", "del"):
            for app in self.g["APPS"]:
                self.main(action, app)
            paths = ET.parse(self.xml).findall("game/path")
            self.assertEqual(len(paths), 1 if action == "del" else 1 + len(self.g["APPS"]))
            self.assertEqual(paths[0].text, "./Store.sh")
        self.assertFalse(list(self.tiles.glob("*.sh")))

    def test_corrupt_xml(self):
        self.xml.write_text("<gameList><game>")
        tile = self.tiles / "NetBoost.sh"
        for action in ("add", "del"):
            if action == "del":
                tile.write_bytes(self.g["launcher"]("netboost"))
            with self.assertRaises(subprocess.CalledProcessError):
                self.main(action, "netboost")
            self.assertEqual(tile.exists(), action == "del")
            self.assertEqual(self.xml.read_bytes(), (self.tiles / "gamelist.xml.bak").read_bytes())

    def test_store_and_custom(self):
        path = self.tiles / "Syncthing.sh"
        path.write_text("custom")
        with self.assertRaises(ValueError):
            self.main("del", "syncthing")
        self.assertEqual(path.read_text(), "custom")
        cfm = self.g["CFM"]
        cfm.mkdir(parents=True)
        (cfm / "VERSION").write_text("1.1.10")
        (cfm / "menu.py").write_text("newer")
        self.main("add", "filemanager")
        self.assertEqual((cfm / "menu.py").read_text(), "newer")

    def test_bfm_upgrade(self):
        old = self.tiles / "BananaFileManager.sh"
        folder = self.data / "store/apps/bananafilemanager"
        folder.mkdir(parents=True)
        (folder / "BananaFileManager.py").touch()
        (folder / "private").write_text("keep")
        old.write_text(f"#!/bin/sh\nexec sh {folder}/launch.sh\n")
        self.xml.write_text("<gameList><game><path>./BananaFileManager.sh</path></game></gameList>")
        with patch("builtins.print") as output:
            self.main("status")
            output.assert_any_call("filemanager", "managed")
        self.main("add", "filemanager")
        self.main("add", "filemanager")
        self.assertFalse(old.exists())
        self.assertFalse(folder.exists())
        self.assertEqual((self.data / "store/backup/bananafilemanager/private").read_text(), "keep")
        self.assertEqual([p.text for p in ET.parse(self.xml).findall("game/path")], ["./CananaFileManager.sh"])

    def test_bfm_store_and_custom(self):
        old = self.tiles / "BananaFileManager.sh"
        old.write_bytes(self.g["store_tile"]("BananaFileManager", self.data / "store/apps/bananafilemanager"))
        custom = self.tiles / "FileManager.sh"
        custom.write_text("custom")
        cfm = self.g["CFM"]
        cfm.mkdir(parents=True)
        for name, value in (("VERSION", "1.2.0"), ("menu.py", "newer"), ("launch.sh", "newer")):
            (cfm / name).write_text(value)
        (self.tiles / "CananaFileManager.sh").write_bytes(self.g["store_tile"]("CananaFileManager", cfm))
        self.main("add", "filemanager")
        self.assertFalse(old.exists())
        self.assertEqual(custom.read_text(), "custom")
        self.assertEqual((cfm / "menu.py").read_text(), "newer")
        old.write_text("custom")
        self.main("del", "filemanager")
        self.assertEqual(old.read_text(), "custom")

    def test_bfm_rollback(self):
        old = self.tiles / "BananaFileManager.sh"
        folder = self.data / "store/apps/bananafilemanager"
        script = f"#!/bin/sh\nexport BFM_DIR={folder}\nexec python3 {folder}/menu.py\n"
        folder.mkdir(parents=True)
        (folder / "BananaFileManager.py").touch()
        old.write_text(script)
        self.xml.write_text("<broken>")
        with self.assertRaises(subprocess.CalledProcessError):
            self.main("add", "filemanager")
        self.assertEqual(old.read_text(), script)
        self.assertTrue((folder / "BananaFileManager.py").is_file())
        self.assertFalse((self.tiles / "CananaFileManager.sh").exists())

    def test_manager_stop(self):
        self.main("add", "filemanager")
        folder = self.g["CFM"]
        (folder / "data").mkdir()
        pidfile = folder / "data/CananaFileManager.pid"
        pidfile.write_text("99999")
        (folder / "CananaFileManager.pid").write_text("99998")
        original = self.g["read"]
        cmd = [b"python3\0" + os.fsencode(folder / "CananaFileManager.py") + b"\0--daemon\0", b""]
        def read(p):
            if str(p) == "/proc/99999/cmdline":
                return cmd.pop(0)
            if str(p) == "/proc/99998/cmdline":
                return b"python3\0unrelated.py\0"
            return original(p)
        with patch.dict(self.g, read=read), patch("os.kill") as kill:
            self.main("del", "filemanager")
            kill.assert_called_once_with(99999, self.g["signal"].SIGTERM)
        self.assertFalse(pidfile.exists())

    def test_cn_catalog_upgrade(self):
        cache = self.data / "store/data/catalog.json"
        cache.parent.mkdir(parents=True)
        cache.write_text('{"apps":[{"id":"bananafilemanager"}]}')
        packaged = self.share / "apps/store/catalog.json"
        packaged.parent.mkdir(parents=True)
        packaged.write_text('{"apps":[{"id":"cananafilemanager"}]}')
        self.main("migrate-catalog")
        self.assertIn("cananafilemanager", cache.read_text())
        self.assertNotIn("bananafilemanager", cache.read_text())
        fresh = '{"apps":[{"id":"cananafilemanager"},{"id":"new"}]}'
        cache.write_text(fresh)
        self.main("migrate-catalog")
        self.assertEqual(cache.read_text(), fresh)

    def test_cfm_dual_screen_upgrade(self):
        cfm = self.g["CFM"]
        tile = self.tiles / "CananaFileManager.sh"
        tile.write_bytes(self.g["old_file_tile"]())
        (cfm / "cert").mkdir(parents=True)
        (cfm / "cert/cert.pem").write_text("private")
        (cfm / "VERSION").write_text("1.0.10")
        (cfm / "menu.py").write_text("single")
        self.main("add", "filemanager")
        self.assertEqual((cfm / "menu.py").read_text(), "bundled")
        self.assertIn("launch.sh", tile.read_text())
        self.assertTrue((cfm / "launch.sh").is_file())
        self.assertEqual((cfm / "cert/cert.pem").read_text(), "private")

    def test_missing_payload(self):
        old = self.tiles / "FileManager.sh"
        old.write_bytes(self.g["LEGACY_FILE"])
        (self.share / "filemanager/menu.py").unlink()
        (self.usr / "bin/syncthing").unlink()
        for app in ("filemanager", "syncthing"):
            with self.assertRaises(FileNotFoundError):
                self.main("add", app)
        self.assertTrue(old.exists())
        self.assertFalse((self.tiles / "Syncthing.sh").exists())

    def test_legacy_rollback_and_retry(self):
        old = self.tiles / "FileManager.sh"
        old.write_bytes(self.g["LEGACY_FILE"])
        # Fail after the new files and launcher have already been written.
        self.xml.write_text("<gameList>")
        with self.assertRaises(subprocess.CalledProcessError):
            self.main("add", "filemanager")
        self.assertEqual(old.read_bytes(), self.g["LEGACY_FILE"])
        self.assertFalse((self.tiles / "CananaFileManager.sh").exists())
        self.assertFalse((self.g["CFM"] / "VERSION").exists())
        self.xml.write_text("<gameList><game><path>./FileManager.sh</path></game></gameList>")
        self.main("add", "filemanager")
        self.assertFalse(old.exists())
        self.assertEqual([p.text for p in ET.parse(self.xml).findall("game/path")], ["./CananaFileManager.sh"])

    def test_board(self):
        board = self.conf / "board"
        model = self.conf / "model"
        cmdline = self.conf / "cmdline"
        cmdline.write_text("")
        for config, device, expected in (("rgds", "", "rgds"), ("rgds-plus", "", "rgds-plus"),
                                         ("universal", "Anbernic RG DS Plus", "rgds-plus"),
                                         ("universal", "Anbernic RG DS", "rgds"), ("", "", "")):
            board.write_text(config)
            model.write_text(device)
            result = subprocess.check_output(["sh", LIB / "board", board, model, cmdline], env={"PATH": os.environ["PATH"]})
            self.assertEqual(result.decode().strip(), expected)

    def test_full(self):
        with patch.object(os, "fsync", side_effect=OSError(28, "full")):
            for action, app in (("done", None), ("add", "netboost")):
                with self.assertRaises(OSError):
                    self.main(action, app)
        self.assertFalse((self.conf / ".cn-apps-rev").exists())
        self.assertFalse(list(self.tiles.iterdir()))


if __name__ == "__main__":
    unittest.main()
