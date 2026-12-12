"""The C++ renderer must use every checked input and require every argument."""

import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools/pluss_cli"))
from plussist_planner import Plan, PlanError  # noqa: E402
from plussist_render import render_plan  # noqa: E402


class RenderTests(unittest.TestCase):
    def test_multi_input_graph_renders_from_plan(self):
        records = [
            {"rule": "load", "inputs": [], "output": "Frame", "slug": "x/load", "signature": "Frame load()",
             "expression": "Frame::load({path})", "variable": "data"},
            {"rule": "column", "inputs": ["Frame"], "output": "Column", "slug": "x/column", "signature": "Column column()",
             "expression": "{input0}.column({name})", "variable": "values"},
            {"rule": "assign", "inputs": ["Frame", "Column"], "output": "Frame", "slug": "x/assign", "signature": "Frame assign()",
             "expression": "{input0}.assign({name}, {input1})", "variable": "result"},
            {"rule": "save", "inputs": ["Frame"], "output": None, "slug": "x/save", "signature": "void save()",
             "expression": "{input0}.save({path})"},
        ]
        plan = Plan(records)
        plan.solve_graph(["save", "assign", "column", "load"], after={"save": {"assign"}},
                         output_names={row["rule"]: row["variable"] for row in records if "variable" in row})
        code = render_plan(plan, records, {"load": {"path": '"in.csv"'}, "column": {"name": '"sales"'},
                                           "assign": {"name": '"target"'}, "save": {"path": '"out.csv"'}},
                           includes=("<frame.h>",))
        self.assertIn('auto result = data.assign("target", values);', code)
        self.assertIn('result.save("out.csv");', code)
        with self.assertRaisesRegex(PlanError, "lacks an argument"):
            render_plan(plan, records, {"load": {}}, includes=("<frame.h>",))
        broken = [dict(row) for row in records]
        broken[2]["expression"] = "{input0}.assign({name})"
        with self.assertRaisesRegex(PlanError, "omits an input"):
            render_plan(plan, broken, {"load": {"path": '"in.csv"'}, "column": {"name": '"sales"'},
                                       "assign": {"name": '"target"'}, "save": {"path": '"out.csv"'}},
                        includes=("<frame.h>",))


if __name__ == "__main__":
    unittest.main()
