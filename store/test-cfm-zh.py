"""Offline checks for the China Edition CFM presentation layer."""
import importlib.util
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location(
    "cfm_store", HERE.parent / "system/rootfs/usr/share/banana/filemanager/store.py")
cfm = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cfm)


class StoreChinese(unittest.TestCase):
    def test_coverage(self):
        apps = json.loads((HERE / "catalog.json").read_text(encoding="utf8"))["apps"]
        zh = json.loads((HERE / "catalog.zh-CN.json").read_text(encoding="utf8"))
        self.assertEqual(zh, json.loads(Path(cfm.CN_CATALOG_ZH_LOCAL).read_text(encoding="utf8")))
        for app in apps:
            for field in ("summary", "description", "genre"):
                with self.subTest(app=app["id"], field=field):
                    self.assertRegex(zh.get(app["id"], {}).get(field, ""), "[一-龥]")

    def test_translation_mirror_offline(self):
        row = dict(id="balatrobanana", name="Balatro Native", genre="Game",
                   summary="English", description="English", have="", new="1.0.3", state="install")
        with tempfile.TemporaryDirectory() as tmp, patch.multiple(
                cfm, CN_WORK_DIR=tmp, CN_WORK_CATALOG=str(Path(tmp) / "catalog.json"),
                _find_cli=lambda: "store", _extras=lambda ids: [], _ports_list=list,
                _cli_list=lambda: ([row], {row["id"]: "English"}, {}, 0, "")):
            def refresh(zh):
                def fetch(url, **kwargs):
                    if "catalog.zh-CN.json" in url:
                        return json.dumps(zh).encode() if zh else None
                    return json.dumps({"apps": [row]}).encode()
                with patch.object(cfm, "_fetch", side_effect=fetch):
                    self.assertTrue(cfm._fetch_cn_catalog()[0])
                return json.loads(cfm.api_list()[2])["apps"][0]
            app = refresh(None)
            self.assertIn("小丑牌", app["summary"])
            self.assertIn("正版", app["summary"])
            self.assertIn("掌机", app["desc"])
            self.assertEqual(app["genre"], "卡牌游戏")
            self.assertEqual(app["new"], "1.0.3")
            refresh({row["id"]: {"summary": "新译文", "new": "9"}})
            self.assertEqual(refresh(None)["summary"], "新译文")

    def test_list(self):
        apps = json.loads((HERE / "catalog.json").read_text(encoding="utf8"))["apps"]
        strings = json.loads((HERE / "catalog.zh-CN.json").read_text(encoding="utf8"))
        apps.append(dict(id="untranslated", name="New", summary="New app", genre="Tool",
                         description="Original"))

        def cli_list():
            rows = [dict(a, have="", new="1.2.3", state="available")
                    for a in cfm._load_catalog()["apps"]]
            return rows, {a["id"]: a.get("description", "") for a in rows}, {}, 0, ""

        with tempfile.TemporaryDirectory() as tmp, patch.dict(os.environ, {}, clear=True), patch.multiple(
                cfm, CN_WORK_DIR=tmp, CN_WORK_CATALOG=str(Path(tmp) / "catalog.json"),
                CN_CATALOG_LOCAL=str(HERE / "catalog.json"),
                CN_CATALOG_ZH_LOCAL=str(HERE / "catalog.zh-CN.json"),
                _find_cli=lambda: "store", _cli_list=cli_list, _extras=lambda ids: []):
            def listing():
                return json.loads(cfm.api_list()[2])["apps"]

            def refresh(translations):
                raw = json.dumps({"apps": apps}).encode()
                with patch.object(cfm, "_fetch", side_effect=[raw, json.dumps(translations).encode()]):
                    self.assertTrue(cfm._fetch_cn_catalog()[0])

            refresh(strings)
            result = listing()
            self.assertEqual(len(result), len(apps))
            for app in result[:-1]:
                if app["id"] in strings:
                    for key, field in (("genre", "genre"), ("summary", "summary"), ("desc", "description")):
                        self.assertEqual(app[key], strings[app["id"]][field])
                        self.assertRegex(app[key], "[一-龥]")
                self.assertEqual(app["new"], "1.2.3")
            self.assertEqual(result[-1]["desc"], "Original")
            self.assertEqual(result[-1]["summary"], "New app")
            refresh({"untranslated": {"summary": "Updated", "new": "9"}})
            with patch.object(cfm, "_fetch", return_value=b"bad"):
                self.assertFalse(cfm._fetch_cn_catalog()[0])
            self.assertEqual(listing()[-1]["summary"], "Updated")
            self.assertEqual(listing()[-1]["desc"], "Original")
            self.assertNotIn("new", cfm._catalog_map()["untranslated"])


if __name__ == "__main__":
    unittest.main()
