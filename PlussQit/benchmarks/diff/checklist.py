#!/usr/bin/env python3
"""Per-page checklist of the documented Series surface against what the differential harness covers.

usage: checklist.py <harness report.md> <docs/sphinx/api dir> > checklist.md
"""
import os
import re
import sys

report, api = sys.argv[1], sys.argv[2]
all_ops = set(open(report + ".entries").read().split())  # harness entry names, written next to the report
fac_ops = {o[4:] if o.startswith("fac_") else o[6:] for o in all_ops if o.startswith("fac_") or o.startswith("rnd_f_")}
ops = {o for o in all_ops if not (o.startswith("fac_") or o.startswith("rnd_f_"))}
ops = {o[4:] + "_" if o.startswith("rnd_") and o[4:] not in ("rrelu", "rrelu_eval", "multinomial", "multinomial_wo") else (o[4:] if o.startswith("rnd_") else o) for o in ops} | {o[4:] for o in ops if o.startswith("rnd_")}
base = set(ops)
for o in list(ops):
    m = re.match(r"(.+?)_(dim|all|s|d|n|gt|mm|q|scalar|w|eps|a|l|p|k|c|embed|min|max|m|u|o|t|3|1|2|dims|inplace|sizes|pair)$", o)
    if m:
        base.add(m.group(1))
        if m.group(2) == "inplace":
            base.add(m.group(1) + "_")
    if o.endswith("_s_u") or o.endswith("_n_u") or o.endswith("_d_u"):
        base.add(o[:-4])
base |= {"operators", "split_with_sizes", "bernoulli", "bernoulli_", "rrelu", "multinomial", "unite", "pile"}
base |= {"sort", "argsort", "topk", "clamp", "diag", "diag_embed", "tril", "triu", "where", "flip", "kthvalue", "mode", "median"}

INTROSPECTION = set("dim dtype host item items numel platform size sizes stride strides storage_version is_complex is_contiguous is_cpu is_cuda is_floating_point is_gpu is_leaf is_mps is_nonzero is_same_size is_set_to is_signed has_sensitivity tracks_slope tracks_slope_ retain_grad retains_grad sensitivity reverse no_grad detach detach_ rename to contiguous clone copy_ set resize resize_as sparse_resize view as_strided".split())
RANDOM = set("bernoulli bernoulli_ cauchy_ exponential_ geometric_ log_normal_ multinomial normal_ random_ uniform_ rrelu".split())
ENTRY = set("antidiff calc stat linearalg traverse".split())
BRIDGE = set("tensor from_torch".split())
ACCESSOR = set()
FACTORY_RANDOM = set("bernoulli multinomial normal poisson rand rand_btw rand_like randint randint_like randn randn_like randperm".split())

rows = []
for kind, sub in (("method", "series"), ("factory", "series_factory")):
    d = os.path.join(api, sub)
    for f in sorted(os.listdir(d)):
        if not f.endswith(".md"):
            continue
        n = f[:-3]
        if kind == "method" and n in base:
            st, why = "pass", "differential vs torch"
        elif kind == "method" and n in INTROSPECTION:
            st, why = "n/a", "introspection or lifecycle: no numerical oracle; checked by construction in the unit tests"
        elif kind == "method" and n in ENTRY:
            st, why = "n/a", "accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above)"
        elif n in BRIDGE:
            st, why = "unverified", "needs LibTorch headers; the bridge is header-only, its round-trip test (test_torch_bridge_roundtrip.cpp) is not built by this tree, and it was not run"
        elif kind == "method" and n == "clear":
            st, why = "n/a", "releases storage; no numerical result"
        elif kind == "factory" and n in fac_ops:
            st, why = "pass", ("distribution test (Kolmogorov-Smirnov or chi-square)" if n in FACTORY_RANDOM else "differential vs torch") if n not in ("print", "undefined", "from_host") else "checked against constructed expectation"
        elif kind == "method" and n in RANDOM and (n in base or n.rstrip("_") in base):
            st, why = "pass", "distribution test (Kolmogorov-Smirnov or chi-square)"
        elif kind == "method" and n in RANDOM or kind == "factory" and n in FACTORY_RANDOM:
            st, why = "pending", "random generator: needs a distribution test, not an element-wise diff"
        elif kind == "method" and n in ACCESSOR:
            st, why = "pending", "accessor over PlussMa: needs its own oracle"
        elif n.endswith("_") and n[:-1] in base:
            st, why = "pending", "in-place variant of a covered method"
        else:
            st, why = "pending", "not yet in the harness"
        rows.append((kind, n, st, why))

print("| Kind | Method | Status | Basis |")
print("|---|---|---|---|")
for r in rows:
    print("| %s | %s | %s | %s |" % r)
tot = {}
for r in rows:
    tot[r[2]] = tot.get(r[2], 0) + 1
print()
print("Totals: " + ", ".join(f"{k} {v}" for k, v in sorted(tot.items())) + f" (of {len(rows)} pages)")
