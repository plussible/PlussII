"""The native ask command must not ship the website assistant or Python ask runtime."""

from pathlib import Path
import tomllib
import unittest


ROOT = Path(__file__).resolve().parents[2]


class AskPackageTests(unittest.TestCase):
    def test_native_ask_assets_only(self):
        package = tomllib.loads((ROOT / "plussmap.toml").read_text())["package"]
        files = package["files"]
        for destination in ("share/pluss/docs", "share/pluss/ask/algorithms"):
            self.assertIn(destination, files)
            for source in files[destination]:
                self.assertNotIn("plussist", source.lower())
                self.assertFalse(source.endswith(".py"), source)
                self.assertTrue((ROOT / source).is_file() or source.startswith("${gen}/"), source)
        self.assertFalse(any("pluss_ask.py" in source for values in files.values() for source in values))
        cmake = (ROOT / "PlussTils/CMakeLists.txt").read_text()
        self.assertNotIn("pluss_ask.py", cmake)
        self.assertNotIn("docs/plussist/", cmake)


if __name__ == "__main__":
    unittest.main()
