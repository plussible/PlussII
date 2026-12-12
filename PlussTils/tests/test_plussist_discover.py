"""Discovery should propose rules from evidence without activating unsafe methods."""

import sys
from pathlib import Path
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pluss_cli"))
from plussist_discover import discover_series  # noqa: E402


ROOT = Path(__file__).resolve().parents[2]


class DiscoverTests(unittest.TestCase):
    def test_reference_contract_controls_candidate_selection(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp) / "PlussQit/docs/sphinx/api/series"
            folder.mkdir(parents=True)
            template = ("# Series::{name}\n\n## Signature\n\n```cpp\nSeries Series::{name}() const\n```\n\n"
                        "## What It Does\n\nApplies a function elementwise.\n\n"
                        "## Returns\n\nA Series with the same shape.\n\n{extra}")
            (folder / "safe.md").write_text(template.format(name="safe", extra=""))
            (folder / "guarded.md").write_text(template.format(
                name="guarded", extra="## Input Rules\n\nOnly integral inputs are supported.\n"))
            (folder / "stale.md").write_text(template.format(name="other", extra=""))
            report = discover_series(temp)
            self.assertEqual([row["method"] for row in report["candidates"]], ["safe"])
            self.assertIn("dtype or input rules need a guard", report["needs_review"][0]["reasons"])
            self.assertEqual(report["noarg_methods"], 2)

    def test_real_references_produce_review_queue(self):
        report = discover_series(ROOT)
        candidates = {row["method"] for row in report["candidates"]}
        review = {row["method"] for row in report["needs_review"]}
        self.assertIn("exp", candidates)
        self.assertIn("factor", review)
        self.assertNotIn("factor", candidates)
        self.assertGreater(len(candidates), 18)


if __name__ == "__main__":
    unittest.main()
