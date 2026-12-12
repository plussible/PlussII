"""The shared plan must reject invalid data flow and stale API evidence."""

import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pluss_cli"))
from plussist_planner import Plan, PlanError  # noqa: E402


class PlanTests(unittest.TestCase):
    def setUp(self):
        self.rules = [
            {"rule": "load", "inputs": [], "output": "DataFrame", "slug": "data/load", "signature": "DataFrame load()"},
            {"rule": "feature", "inputs": ["DataFrame"], "output": "Shelf", "slug": "data/feature", "signature": "Shelf feature()"},
            {"rule": "sum", "inputs": ["Shelf"], "output": "Scalar", "slug": "data/sum", "signature": "Scalar sum()"},
            {"rule": "save", "inputs": ["DataFrame"], "output": None, "slug": "data/save", "signature": "void save()"},
        ]

    def test_multi_step_plan_and_sources(self):
        plan = Plan(self.rules)
        plan.add("load", output="frame")
        plan.add("feature", ("frame",), "values")
        plan.add("sum", ("values",), "total")
        plan.add("save", ("frame",))
        rows = [{"slug": rule["slug"], "source": rule["slug"]} for rule in self.rules]
        bodies = {rule["slug"]: f"## Signature\n\n```cpp\n{rule['signature']}\n```"
                  for rule in self.rules}
        self.assertEqual(plan.sources(rows, lambda row: bodies[row["slug"]]),
                         ["data/load", "data/feature", "data/sum", "data/save"])

    def test_type_and_shape_mismatches_stop_plan(self):
        plan = Plan(self.rules)
        plan.add("load", output="frame")
        plan.add("feature", ("frame",), "values")
        plan.add("sum", ("values",), "total")
        with self.assertRaisesRegex(PlanError, "needs Shelf"):
            plan.add("sum", ("total",), "other")
        with self.assertRaisesRegex(PlanError, "needs DataFrame"):
            plan.add("save", ("values",))
        with self.assertRaisesRegex(PlanError, "duplicate output"):
            plan.add("feature", ("frame",), "values")

    def test_changed_documentation_disables_rule(self):
        plan = Plan(self.rules)
        plan.add("load", output="frame")
        rows = [{"slug": "data/load"}]
        with self.assertRaisesRegex(PlanError, "documentation changed"):
            plan.sources(rows, lambda _: "## Signature\n\n```cpp\nDataFrame read()\n```\n\n## Notes\n\nDataFrame load()")

    def test_shape_preserving_rule_can_follow_reduction(self):
        rules = [
            {"rule": "sum", "inputs": ["Series1D"], "output": "SeriesScalar", "slug": "series/sum", "signature": "Series sum()"},
            {"rule": "square", "inputs": ["SeriesAny"], "output": "$0", "slug": "series/square", "signature": "Series square()"},
        ]
        plan = Plan(rules)
        plan.seed("input", "Series1D")
        plan.add("sum", ("input",), "total")
        plan.add("square", ("total",), "squared_total")
        self.assertEqual(plan.values["squared_total"], "SeriesScalar")
        with self.assertRaisesRegex(PlanError, "needs Series1D"):
            plan.add("sum", ("squared_total",), "invalid")

    def test_goal_search_reorders_requested_operations_by_type(self):
        rules = [
            {"rule": "sqrt", "inputs": ["SeriesAny"], "output": "$0", "slug": "series/sqrt", "signature": "Series sqrt()"},
            {"rule": "sum", "inputs": ["Series1D"], "output": "SeriesScalar", "slug": "series/sum", "signature": "Series sum()"},
            {"rule": "mean", "inputs": ["Series1D"], "output": "SeriesScalar", "slug": "series/mean", "signature": "Series mean()"},
        ]
        plan = Plan(rules)
        self.assertEqual(plan.solve_unary("Series1D", ["mean", "sqrt"], "mean"), ("sqrt", "mean"))
        self.assertEqual(plan.solve_unary("Series1D", ["sqrt", "sum"], "sqrt"), ("sum", "sqrt"))
        with self.assertRaisesRegex(PlanError, "no type-correct path"):
            plan.solve_unary("Series1D", ["mean", "sum"], "mean")
        with self.assertRaisesRegex(PlanError, "invalid or ambiguous goal"):
            plan.solve_unary("Series1D", ["sqrt", "sqrt"], "sqrt")

    def test_graph_scheduler_binds_branch_and_multi_input_action(self):
        rules = [
            {"rule": "load", "inputs": [], "output": "Frame", "slug": "x/load", "signature": "Frame load()"},
            {"rule": "column", "inputs": ["Frame"], "output": "Column", "slug": "x/column", "signature": "Column column()"},
            {"rule": "scale", "inputs": ["Column"], "output": "Column", "slug": "x/scale", "signature": "Column scale()"},
            {"rule": "assign", "inputs": ["Frame", "Column"], "output": "Frame", "slug": "x/assign", "signature": "Frame assign()"},
            {"rule": "save", "inputs": ["Frame"], "output": None, "slug": "x/save", "signature": "void save()"},
        ]
        plan = Plan(rules)
        plan.solve_graph(["save", "assign", "scale", "column", "load"],
                         after={"assign": {"load", "scale"}, "save": {"assign"}})
        self.assertEqual([step.rule.name for step in plan.steps], ["load", "column", "scale", "assign", "save"])
        self.assertEqual(plan.steps[3].inputs, ("value_0", "value_2"))
        self.assertEqual(plan.steps[4].inputs, ("value_3",))
        with self.assertRaisesRegex(PlanError, "no type-correct schedule"):
            Plan(rules).solve_graph(["load", "column", "scale", "assign"],
                                    after={"column": {"assign"}, "assign": {"scale"}})


if __name__ == "__main__":
    unittest.main()
