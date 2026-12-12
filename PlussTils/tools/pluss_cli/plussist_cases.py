"""Learn reusable operation and dataflow shapes from checked workflow cases."""

from collections import defaultdict

from plussist_planner import Plan, PlanError


class CaseLibrary:
    def __init__(self, knowledge, cases, entries, read_page):
        if not isinstance(cases, dict) or cases.get("version") != 1:
            raise PlanError("invalid workflow cases")
        records = knowledge["operations"]
        by_name = {record["rule"]: record for record in records}
        examples = defaultdict(set)
        pages = {}
        def cached_page(row):
            slug = row["slug"]
            if slug not in pages:
                pages[slug] = read_page(row)
            return pages[slug]
        for case in cases.get("examples", []):
            names = case.get("steps")
            if (not isinstance(names, list) or not names or len(names) > 8 or
                    any(name not in by_name for name in names)):
                raise PlanError("invalid workflow example")
            plan = Plan(records)
            plan.seed("input", case.get("input_type"))
            receiver = "input"
            for index, name in enumerate(names):
                output = f"step_{index}"
                plan.add(name, (receiver,), output)
                receiver = output
            if plan.values[receiver] != case.get("output_type"):
                raise PlanError("workflow example has the wrong output type")
            plan.sources(entries, cached_page)
            profile = tuple(by_name[name]["kind"] for name in names)
            examples[profile].add(tuple(names))
        # Two different checked instances are the minimum evidence for a
        # generalized operation-family sequence. A single case stays a case.
        self.profiles = {profile for profile, instances in examples.items() if len(instances) >= 2}
        self.by_name = by_name

    def order(self, requested, goal_rule):
        plan = Plan(list(self.by_name.values()))
        order = plan.solve_unary("Series1D", requested, goal_rule)
        profile = tuple(self.by_name[name]["kind"] for name in order)
        if profile not in self.profiles:
            raise PlanError("no verified workflow family covers this request")
        return order


class GraphCaseLibrary:
    """Infer stable producer-consumer edges from examples with renamed values."""

    def __init__(self, knowledge, cases, entries, read_page):
        if not isinstance(cases, dict) or cases.get("version") != 1:
            raise PlanError("invalid graph cases")
        records = knowledge["checks"]
        examples = []
        pages = {}
        def cached_page(row):
            if row["slug"] not in pages:
                pages[row["slug"]] = read_page(row)
            return pages[row["slug"]]
        for case in cases.get("examples", []):
            steps = case.get("steps")
            if not isinstance(steps, list) or not steps or len(steps) > 16:
                raise PlanError("invalid graph example")
            plan = Plan(records)
            producer = {}
            edges = {}
            for step in steps:
                name = step["rule"]
                inputs = tuple(step["inputs"])
                output = step.get("output")
                if name in edges:
                    raise PlanError("graph example repeats an action")
                edges[name] = frozenset(producer[value] for value in inputs if value in producer)
                plan.add(name, inputs, output)
                if output is not None:
                    producer[output] = name
            plan.sources(entries, cached_page)
            examples.append((frozenset(edges), edges))
        if len(examples) < 2 or any(names != examples[0][0] for names, _ in examples):
            raise PlanError("graph family needs two examples with the same actions")
        names = examples[0][0]
        self.after = {name: frozenset.intersection(*(edges[name] for _, edges in examples)) for name in names}

    def dependencies(self, requested):
        requested = set(requested)
        if not requested <= self.after.keys():
            raise PlanError("graph family does not cover an action")
        return {name: parents & requested for name, parents in self.after.items() if name in requested}
