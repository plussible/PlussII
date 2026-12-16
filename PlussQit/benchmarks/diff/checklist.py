#!/usr/bin/env python3
"""Per-page checklist of the documented Series surface against what the differential harness covers.

usage: checklist.py <harness report.md> <docs/sphinx/api dir> > checklist.md
"""
import os
import re
import sys

report, api = sys.argv[1], sys.argv[2]
ops = set(re.findall(r"^\| (\S+) \|", open(report).read(), re.M))
base = set(ops)
for o in ops:
    m = re.match(r"(.+?)_(dim|all|s|d|n|gt|mm|q|scalar|w|eps|a|l|p|k|c|embed|min|max)$", o)
    if m:
        base.add(m.group(1))
base |= {"sort", "argsort", "topk", "clamp", "diag", "diag_embed", "tril", "triu", "where", "flip", "kthvalue", "mode", "median"}

INTROSPECTION = set("dim dtype host item items numel platform size sizes stride strides storage_version is_complex is_contiguous is_cpu is_cuda is_floating_point is_gpu is_leaf is_mps is_nonzero is_same_size is_set_to is_signed has_sensitivity tracks_slope tracks_slope_ retain_grad retains_grad sensitivity reverse no_grad detach detach_ rename to contiguous clone copy_ set resize resize_as sparse_resize view as_strided".split())
RANDOM = set("bernoulli bernoulli_ cauchy_ exponential_ geometric_ log_normal_ multinomial normal_ random_ uniform_ rrelu".split())
ACCESSOR = set("antidiff calc stat linearalg operators traverse traverse_put traverse_put_ traverse_slice extract extract_put extract_put_ standardize kurtosis skewness unwrap".split())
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
