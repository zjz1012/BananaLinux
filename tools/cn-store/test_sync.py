import json
from pathlib import Path
import tempfile
import unittest
from sync import ABSENT, merge, CFM, BFM, git, sync


class CatalogTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.repo = self.root / "up"
        self.store = self.root / "store"
        self.store.mkdir()
        self.repo.mkdir()
        (self.repo / "store").mkdir()
        git(self.repo, "init", "-q")
        (self.store / "check-catalog.py").write_bytes(
            (Path(__file__).resolve().parents[2] / "store/check-catalog.py").read_bytes())
        self.catalog = self.store / "catalog.json"
        self.base = [{"id": "shared", "package": {"dest": "old", "keep": ["a"]}},
                     {"id": "removed"}, {"id": BFM}]
        self.local = [{"id": "shared", "package": {"dest": "cn", "keep": ["a"]}},
                      {"id": "removed"}, {"id": CFM}, {"id": "local"}]
        self.catalog.write_text(json.dumps(dict(schema=1, apps=self.local)))
        (self.store / ".cn-upstream").write_text(self.commit(self.base))

    def commit(self, apps):
        (self.repo / "store/catalog.json").write_text(json.dumps(dict(schema=1, apps=apps)))
        git(self.repo, "add", ".")
        git(self.repo, "-c", "user.name=test", "-c", "user.email=test@example.org", "commit", "-qm", "test")
        return git(self.repo, "rev-parse", "HEAD").decode().strip()

    def test_merge(self):
        image = "apps/new/icon.png"
        icon = self.repo / "store" / image
        icon.parent.mkdir(parents=True)
        icon.write_bytes(b"\x89PNG\r\n\x1a\nnew")
        tip = self.commit([{"id": "shared", "package": {"dest": "up", "keep": ["b"]}},
                           {"id": "new", "icon": image}, {"id": BFM}, {"id": CFM, "name": "up"}])
        sync(self.root, self.repo, tip, False)
        self.assertFalse((self.store / image).exists())
        sync(self.root, self.repo, tip, True)
        result = {a["id"]: a for a in json.loads(self.catalog.read_text())["apps"]}
        self.assertEqual(set(result), {"shared", "new", "removed", "local", CFM})
        self.assertEqual(result[CFM], {"id": CFM})
        self.assertEqual(result["shared"]["package"], {"dest": "cn", "keep": ["b"]})
        self.assertEqual((self.store / image).read_bytes(), icon.read_bytes())
        self.assertEqual((self.store / ".cn-upstream").read_text().strip(), tip)
        before = self.catalog.read_bytes()
        sync(self.root, self.repo, tip, True)
        self.assertEqual(before, self.catalog.read_bytes())

    def test_early_import(self):
        def app(v, repo="original"):
            return {"id": "early", "release": {
                "url": f"https://github.com/{repo}/app/releases/download/v{v}/app-{v}.zip",
                "version": v, "size": 42, "sha256": v}}
        old, new = app("1.0.9"), app("1.0.10")
        self.assertEqual(merge(ABSENT, old, new, "early", []), new)
        for other in (app("1.0.8"), app("1.0.10", "fork"), dict(new, name="custom")):
            self.assertEqual(merge(ABSENT, old, other, "early", []), old)
        custom = app("1.0.9", "fork")
        self.assertEqual(merge(old, custom, new, "early", []), custom)

    def test_bad_image(self):
        for path in ("apps/new/missing.png", "apps/new/../../escape.png"):
            tip = self.commit(self.base + [{"id": "new", "icon": path}])
            with self.assertRaises(ValueError):
                sync(self.root, self.repo, tip, True)
            self.assertEqual(json.loads(self.catalog.read_text())["apps"], self.local)


if __name__ == "__main__":
    unittest.main()
