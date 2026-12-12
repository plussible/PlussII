"""Shared typed plan and source checks for no-model Plussist workflows."""

from dataclasses import dataclass
from collections import deque
import re
from typing import Optional, Tuple


class PlanError(ValueError):
    """The requested actions cannot form a complete, documented program."""


TYPE_FAMILIES = {
    "SeriesAny": frozenset({"Series1D", "SeriesScalar"}),
}


@dataclass(frozen=True)
class Rule:
    name: str
    inputs: Tuple[str, ...]
    output: Optional[str]
    slug: str
    signature: str

    @classmethod
    def from_record(cls, record):
        try:
            name = record["rule"]
            inputs = record["inputs"]
            output = record["output"]
            slug = record["slug"]
            signature = record["signature"]
        except (KeyError, TypeError) as error:
            raise PlanError("incomplete operation rule") from error
        if (not isinstance(name, str) or not name or not isinstance(inputs, list) or
                any(not isinstance(item, str) or not item for item in inputs) or
                (output is not None and (not isinstance(output, str) or not output)) or
                not isinstance(slug, str) or not slug or not isinstance(signature, str) or not signature):
            raise PlanError("invalid operation rule")
        if output == "$0" and not inputs:
            raise PlanError("shape-preserving rule needs an input")
        return cls(name, tuple(inputs), output, slug, signature)


@dataclass(frozen=True)
class Step:
    rule: Rule
    inputs: Tuple[str, ...]
    output: Optional[str]


class Plan:
    def __init__(self, records):
        self.rules = {}
        for record in records:
            rule = Rule.from_record(record)
            if rule.name in self.rules:
                raise PlanError(f"duplicate rule: {rule.name}")
            self.rules[rule.name] = rule
        self.values = {}
        self.steps = []

    def seed(self, name, type_name):
        if name in self.values or not name or not type_name:
            raise PlanError(f"invalid input: {name}")
        self.values[name] = type_name

    @staticmethod
    def accepts(actual, expected):
        return actual == expected or actual in TYPE_FAMILIES.get(expected, ())

    @staticmethod
    def result_type(rule, input_types):
        if rule.output == "$0":
            return input_types[0]
        return rule.output

    def solve_unary(self, seed_type, requested, goal_rule, max_steps=8):
        """Find a complete typed chain whose final operation meets a named goal.

        Search is bounded by the number of distinct requested operations, not
        the number of rules in the registry. It may reorder only when the
        caller has identified an explicit goal, such as "mean of square roots".
        """
        if (not requested or len(requested) > max_steps or len(set(requested)) != len(requested)
                or goal_rule not in requested):
            raise PlanError("invalid or ambiguous goal")
        rules = []
        for name in requested:
            rule = self.rules.get(name)
            if rule is None or len(rule.inputs) != 1 or rule.output is None:
                raise PlanError(f"{name} cannot be used in a unary chain")
            rules.append(rule)
        full = (1 << len(rules)) - 1
        queue = deque([(0, seed_type, ())])
        visited = {(0, seed_type)}
        while queue:
            used, current, path = queue.popleft()
            if used == full:
                if path[-1] == goal_rule:
                    return path
                continue
            for index, rule in enumerate(rules):
                bit = 1 << index
                if used & bit or (rule.name == goal_rule and used | bit != full):
                    continue
                if not self.accepts(current, rule.inputs[0]):
                    continue
                output = self.result_type(rule, (current,))
                key = (used | bit, output)
                if key not in visited:
                    visited.add(key)
                    queue.append((used | bit, output, path + (rule.name,)))
        raise PlanError("no type-correct path reaches the requested goal")

    def solve_graph(self, requested, *, after=None, output_names=None, max_steps=16):
        """Schedule a bounded dataflow graph and bind each typed input.

        `after` contains proven dependencies between requested actions. When
        multiple live values have a required type, the newest one is used.
        Callers must supply dependency edges when that choice is semantic.
        """
        if (not requested or len(requested) > max_steps or len(set(requested)) != len(requested)
                or any(name not in self.rules for name in requested)):
            raise PlanError("invalid graph request")
        after = after or {}
        output_names = output_names or {}
        if any(name not in requested or any(parent not in requested for parent in parents)
               for name, parents in after.items()):
            raise PlanError("graph dependency names an unrequested action")
        pending = list(requested)
        done = set()
        while pending:
            selected = None
            selected_inputs = None
            for name in pending:
                if not set(after.get(name, ())) <= done:
                    continue
                rule = self.rules[name]
                # Do not execute terminal effects before the remaining values
                # needed by the program have been produced.
                if rule.output is None and any(self.rules[other].output is not None for other in pending if other != name):
                    continue
                inputs = []
                for expected in rule.inputs:
                    match = next((value for value, actual in reversed(tuple(self.values.items()))
                                  if self.accepts(actual, expected)), None)
                    if match is None:
                        break
                    inputs.append(match)
                if len(inputs) == len(rule.inputs):
                    selected = name
                    selected_inputs = tuple(inputs)
                    break
            if selected is None:
                raise PlanError("no type-correct schedule satisfies the graph dependencies")
            rule = self.rules[selected]
            output = output_names.get(selected, f"value_{len(self.steps)}") if rule.output is not None else None
            self.add(selected, selected_inputs, output)
            done.add(selected)
            pending.remove(selected)
        return tuple(self.steps)

    def add(self, rule_name, inputs=(), output=None):
        rule = self.rules.get(rule_name)
        if rule is None:
            raise PlanError(f"unknown action: {rule_name}")
        if len(inputs) != len(rule.inputs):
            raise PlanError(f"{rule_name} expects {len(rule.inputs)} inputs")
        for name, expected in zip(inputs, rule.inputs):
            actual = self.values.get(name)
            compatible = self.accepts(actual, expected)
            if not compatible:
                raise PlanError(f"{rule_name} needs {expected}; {name} is {actual or 'unknown'}")
        if (rule.output is None) != (output is None):
            raise PlanError(f"{rule_name} has an invalid output")
        if output is not None:
            if output in self.values or not output:
                raise PlanError(f"duplicate output: {output}")
            self.values[output] = self.result_type(rule, tuple(self.values[name] for name in inputs))
        self.steps.append(Step(rule, tuple(inputs), output))

    def sources(self, entries, read_page):
        by_slug = {row["slug"]: row for row in entries}
        sources = []
        for step in self.steps:
            rule = step.rule
            if rule.slug in sources:
                continue
            row = by_slug.get(rule.slug)
            body = read_page(row) if row else None
            section = re.search(r"^## Signatures?\s*$\n(.*?)(?=^## |\Z)", body or "", re.M | re.S)
            blocks = re.findall(r"```(?:cpp|c\+\+)\s*\n(.*?)\n```", section.group(1), re.S) if section else []
            if not any(rule.signature in block.splitlines() for block in blocks):
                raise PlanError(f"documentation changed for {rule.name}")
            sources.append(rule.slug)
        return sources
