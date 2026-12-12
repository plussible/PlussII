"""Generalized workflow families must come from distinct checked examples."""

import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pluss_cli"))
from plussist_cases import CaseLibrary, GraphCaseLibrary  # noqa: E402
from plussist_planner import PlanError  # noqa: E402
import pluss_ask  # noqa: E402


ROOT = Path(__file__).resolve().parents[2]


class CaseTests(unittest.TestCase):
    def setUp(self):
        folder = ROOT / "PlussTils/docs/plussist"
        self.knowledge = json.loads((folder / "series_knowledge.json").read_text())
        self.cases = json.loads((folder / "series_cases.json").read_text())
        self.entries = [{"slug": op["slug"], "source": f"PlussQit/docs/sphinx/api/series/{op['method']}.md"}
                        for op in self.knowledge["operations"]]
        self.read_page = lambda row: (ROOT / row["source"]).read_text()

    def test_unseen_methods_reuse_learned_workflow_shape(self):
        library = CaseLibrary(self.knowledge, self.cases, self.entries, self.read_page)
        self.assertEqual(library.order(["std", "square"], "std"), ("square", "std"))
        result = pluss_ask.compose_series("Find standard deviation of squares of Series [1, 2, 3]",
                                          self.knowledge, self.entries, self.read_page, self.cases)
        self.assertIsNotNone(result)
        self.assertIn("input.square().std()", result["code"])
        self.assertEqual(result["sources"], ["qit/api/series/square", "qit/api/series/std"])

    def test_one_case_does_not_establish_a_family(self):
        single = {"version": 1, "examples": [self.cases["examples"][0]]}
        library = CaseLibrary(self.knowledge, single, self.entries, self.read_page)
        with self.assertRaisesRegex(PlanError, "no verified workflow family"):
            library.order(["std", "square"], "std")

    def test_stale_evidence_disables_case(self):
        with self.assertRaisesRegex(PlanError, "documentation changed"):
            CaseLibrary(self.knowledge, self.cases, self.entries,
                        lambda row: self.read_page(row).replace("Series::sqrt() const", "Series::sqrt(int) const"))

    def test_dataframe_graph_reuses_branches_in_unseen_subsets(self):
        folder = ROOT / "PlussTils/docs/plussist"
        knowledge = json.loads((folder / "dataframe_knowledge.json").read_text())
        cases = json.loads((folder / "dataframe_cases.json").read_text())
        sources = {"mic/api/dataframe": "PlussMic/docs/sphinx/api/dataframe",
                   "mic/api/dataframe-plot": "PlussMic/docs/sphinx/api/dataframe-plot",
                   "mic/api/shelf": "PlussMic/docs/sphinx/api/shelf",
                   "pl/api/studio": "PlussPl/docs/sphinx/api/studio"}
        entries = [{"slug": check["slug"], "source":
                    f"{sources[check['slug'].rsplit('/', 1)[0]]}/{check['slug'].rsplit('/', 1)[1]}.md"}
                   for check in knowledge["checks"]]
        read_page = lambda row: (ROOT / row["source"]).read_text()
        library = GraphCaseLibrary(knowledge, cases, entries, read_page)
        self.assertEqual(library.dependencies(["load_csv", "features", "mul", "assign", "save_csv"])["assign"],
                         {"load_csv", "mul"})
        feature_save = pluss_ask.compose_dataframe(
            "Load monthly_sales.csv, add target as sales * 1.10, save data to planned.csv",
            knowledge, entries, read_page, cases)
        self.assertIsNotNone(feature_save)
        self.assertIn('auto feature = data.features("sales")', feature_save["code"])
        self.assertIn('auto scaled = feature.mul(1.10)', feature_save["code"])
        self.assertIn('data.assign("target", scaled)', feature_save["code"])
        self.assertIn('planned.save_csv("planned.csv")', feature_save["code"])
        self.assertNotIn(".plot()", feature_save["code"])
        plot_save = pluss_ask.compose_dataframe(
            "Load monthly_sales.csv, plot month against sales, save chart to sales.svg",
            knowledge, entries, read_page, cases)
        self.assertIsNotNone(plot_save)
        self.assertIn('auto accessor = data.plot()', plot_save["code"])
        self.assertIn('accessor.line("month", {"sales"})', plot_save["code"])
        self.assertNotIn(".assign(", plot_save["code"])


if __name__ == "__main__":
    unittest.main()
