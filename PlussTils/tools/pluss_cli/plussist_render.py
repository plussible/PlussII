"""Render a checked dataflow plan from per-operation C++ expressions."""

from string import Formatter

from plussist_planner import PlanError


def render_plan(plan, records, arguments, *, includes, prologue=()):
    by_name = {record["rule"]: record for record in records}
    lines = [f"#include {header}" for header in includes] + ["", "int main() {"]
    lines.extend(f"  {line}" for line in prologue)
    for step in plan.steps:
        spec = by_name[step.rule.name]
        template = spec.get("expression")
        if not isinstance(template, str) or not template:
            raise PlanError(f"no renderer for {step.rule.name}")
        fields = {field for _, field, _, _ in Formatter().parse(template) if field is not None}
        inputs = {f"input{index}": name for index, name in enumerate(step.inputs)}
        if not inputs.keys() <= fields:
            raise PlanError(f"renderer omits an input for {step.rule.name}")
        values = {**inputs, **arguments.get(step.rule.name, {})}
        if not fields <= values.keys() or any(not isinstance(values[field], str) for field in fields):
            raise PlanError(f"renderer lacks an argument for {step.rule.name}")
        expression = template.format_map(values)
        if step.output is None:
            lines.append(f"  {expression};")
        else:
            declaration = spec.get("declaration", "auto")
            if declaration not in ("auto", "auto&"):
                raise PlanError(f"invalid declaration for {step.rule.name}")
            lines.append(f"  {declaration} {step.output} = {expression};")
    lines.append("}")
    return "\n".join(lines)
