"""Regression checks for contributor-facing failure messages."""

import pathlib
import tempfile
import unittest

from check_contribution import check_pr_body
from check_public_tree import generated_path


class ContributionCheckTests(unittest.TestCase):
    def check_body(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "pr.md"
            path.write_text(text, encoding="utf-8")
            return check_pr_body(path)

    def test_complete_disclosure_and_evidence(self):
        errors = self.check_body("""## What this changes
Fixes a numeric edge case.
## How you checked it
`pluss test roots_tests --build-dir build_core` passed on macOS with Clang.
## AI assistance
ChatGPT drafted the test; I reviewed and revised the expected values.
## Checklist
- [x] Reviewed the diff.
## Limitations
Windows was not run.
""")
        self.assertEqual(errors, [])

    def test_empty_template_and_unchecked_evidence(self):
        errors = self.check_body("""## What this changes
<!-- fill in -->
## How you checked it
Looks good.
## AI assistance
AI
## Checklist
- [ ] Tests pass.
## Limitations
<!-- fill in -->
""")
        message = "\n".join(errors)
        self.assertIn("What this changes", message)
        self.assertIn("exact build/test/lint commands", message)
        self.assertIn("unchecked", message)
        self.assertIn("tool name", message)

    def test_ctest_output_is_not_a_report(self):
        self.assertTrue(generated_path(pathlib.PurePosixPath("PlussMa/test/Testing/Temporary/CTestCostData.txt")))
        self.assertFalse(generated_path(pathlib.PurePosixPath("Benchmarks/PlussMa/OPTIMIZER_BENCHMARKING.md")))

    def test_explained_inapplicable_check(self):
        errors = self.check_body("""## What this changes
Documentation only.
## How you checked it
`python3 tools/docs_lint_types.py --check` passed. Platform/compiler: N/A for docs-only work.
## AI assistance
None
## Checklist
- [ ] Numerical reference. N/A: no numerical result changed.
## Limitations
None
""")
        self.assertEqual(errors, [])


if __name__ == "__main__":
    unittest.main()
