import hashlib
import json
from pathlib import Path
import tempfile
import unittest

from scripts.verify_preview import read_manifest, verify

ROOT = Path(__file__).resolve().parents[1]
DIGEST = hashlib.sha256(b"verified").hexdigest()


class VerifyTests(unittest.TestCase):
    def test_good_missing_and_changed(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            manifest = root / "manifest.txt"
            payload = root / "file.txt"
            manifest.write_text(f"{DIGEST}  file.txt\n", encoding="utf-8")
            self.assertEqual(len(verify(manifest, root)[1]), 1)
            payload.write_bytes(b"verified")
            self.assertEqual(verify(manifest, root), (1, []))
            payload.write_bytes(b"changed")
            self.assertEqual(len(verify(manifest, root)[1]), 1)

    def test_rejects_bad_manifest(self):
        with tempfile.TemporaryDirectory() as folder:
            manifest = Path(folder) / "manifest.txt"
            for content in (
                "", "broken", f"{DIGEST}  ../escape",
                f"{DIGEST}  /absolute", f"{DIGEST}  C:/absolute",
                f"{DIGEST}  directory\\file",
                f"{DIGEST}  file\n{DIGEST}  FILE",
                f"{DIGEST}  dir//file",
            ):
                with self.subTest(content=content):
                    manifest.write_text(content, encoding="utf-8")
                    with self.assertRaises(ValueError):
                        read_manifest(manifest)

    def test_release_manifests_and_project(self):
        self.assertEqual(len(read_manifest(ROOT / "SHA256SUMS.txt")), 3)
        self.assertEqual(len(read_manifest(ROOT / "BUILD_SHA256SUMS.txt")), 39)
        project = ROOT / "SourceSnapshot/Starlight/Starlight.uproject"
        self.assertEqual(json.loads(project.read_text(encoding="utf-8-sig"))["EngineAssociation"], "5.9")


if __name__ == "__main__":
    unittest.main()
