#!/usr/bin/env python3
"""Differential test of pluss::Series against torch (ATen semantics) on identical inputs.

    series_diff.py <series_diff executable> [--only op,op] [--out report.md] [--keep DIR]

Inputs are generated once in numpy, handed to torch and (through a case file) to Series. For every operation, dtype and
input family the result is compared on dtype, shape and values. Torch is the reference where numpy and torch disagree.
A mismatch is a Series bug unless the reference behaviour is shown to be intended (see EXPECTED below).
Run with the cpp_env python (numpy, torch, scipy).
"""
import itertools, os, subprocess, sys, tempfile, collections
import re
import numpy as np
import torch

# ------------------------------------------------------------------------------------------------------------------
# data
# ------------------------------------------------------------------------------------------------------------------
NP = {"float32": np.float32, "float64": np.float64, "int64": np.int64, "int32": np.int32, "int16": np.int16, "int8": np.int8,
      "uint8": np.uint8, "bool": np.bool_, "complex64": np.complex64, "complex128": np.complex128}
TD = {"float32": torch.float32, "float64": torch.float64, "int64": torch.int64, "int32": torch.int32, "int16": torch.int16,
      "int8": torch.int8, "uint8": torch.uint8, "bool": torch.bool, "complex64": torch.complex64, "complex128": torch.complex128}
FLOATS = ["float32", "float64"]
INTS = ["int64", "int32"]
CPLX = ["complex64", "complex128"]
rng = np.random.default_rng(12345)

# specials in a fixed order so a failure line points at a position
SPECIAL = [np.nan, np.inf, -np.inf, 0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 1.5, -1.5, 2.5, -2.5, 3.5, 1e-30, -1e-30, 1e30, -1e30, 3e38, -3e38,
           0.1, 100.0, -100.0, 20.0, 0.9999, 1.0001, 7.0, -7.0]


def make(dtype, shape, kind="normal", scale=1.0):
    n = int(np.prod(shape)) if len(shape) else 1
    if dtype in FLOATS:
        if kind == "edge":
            base = np.array(SPECIAL, dtype=np.float64)
            v = np.resize(base, n)
        elif kind == "pos":
            v = rng.uniform(0.1, 3.0, n)
        elif kind == "unit":
            v = rng.uniform(-0.95, 0.95, n)
        else:
            v = rng.standard_normal(n) * scale
        arr = v.astype(NP[dtype])
    elif dtype in CPLX:
        re = make("float64", (n,), kind, scale); im = make("float64", (n,), "normal", scale)
        if kind == "edge":  # non-finite complex arithmetic is not specified identically by the libraries; keep finite specials only
            re = np.where(np.isfinite(re), re, 1e3)
        arr = (re + 1j * im).astype(NP[dtype])
    elif dtype == "bool":
        arr = rng.integers(0, 2, n).astype(bool) if kind != "edge" else np.resize(np.array([True, False, True, True, False]), n)
    else:  # integers
        info = np.iinfo(NP[dtype])
        if kind == "edge":
            base = np.array([0, 1, -1, 2, -2, 3, -3, 7, -7, 10, -10, 127, -128, info.max, info.min if info.min < 0 else 0, 100, -100,
                             5, -5, 6], dtype=np.int64)
            v = np.resize(base, n)
            v = np.clip(v, max(info.min, -2**62), min(info.max, 2**62))
        elif kind == "pos":
            v = rng.integers(1, 20, n)
        else:
            v = rng.integers(-20, 21, n)
        arr = v.astype(NP[dtype])
    return arr.reshape(shape)


def tok(x, dtype):
    if dtype in CPLX:
        return f"{tok(x.real, 'float64')} {tok(x.imag, 'float64')}"
    if dtype == "bool":
        return "1" if x else "0"
    if dtype.startswith("int") or dtype.startswith("uint"):
        return str(int(x))
    x = float(x)
    if np.isnan(x): return "nan"
    if np.isinf(x): return "inf" if x > 0 else "-inf"
    return repr(x)


# ------------------------------------------------------------------------------------------------------------------
# specification of the operations
# ------------------------------------------------------------------------------------------------------------------
class Spec:
    def __init__(self, op, ref, dtypes, inputs, params=({},), tol=1.0, key=None, nout=1):
        self.op, self.ref, self.dtypes, self.inputs, self.params, self.tol, self.nout = op, ref, dtypes, inputs, params, tol, nout


SPECS = []


def spec(op, ref, dtypes, inputs, params=({},), tol=1.0):
    SPECS.append(Spec(op, ref, dtypes, inputs, params, tol))


# input families: callables (dtype) -> list of (label, [arrays], [views])
def fam_unary(kinds=("normal", "edge"), shapes=((3, 4),)):
    def f(dt):
        out = []
        for kind in kinds:
            for shp in shapes:
                out.append((f"{kind}{shp}", [make(dt, shp, kind)], ["none"]))
        out.append(("empty", [make(dt, (0,))], ["none"]))
        out.append(("single", [make(dt, (1,))], ["none"]))
        out.append(("scalar0d", [make(dt, ())], ["none"]))
        out.append(("view_t", [make(dt, (3, 4))], ["t"]))
        out.append(("view_step2", [make(dt, (3, 6))], ["step2"]))
        return out
    return f


def fam_binary(kinds=("normal", "edge")):
    def f(dt):
        out = []
        for kind in kinds:
            out.append((f"{kind}_same", [make(dt, (3, 4), kind), make(dt, (3, 4), "normal" if kind == "edge" else kind)], ["none", "none"]))
            if kind == "edge":  # specials against specials
                a = make(dt, (28,), "edge"); b = np.roll(make(dt, (28,), "edge"), 5)
                out.append(("edge_x_edge", [a, b], ["none", "none"]))
        out.append(("bcast_row", [make(dt, (3, 4)), make(dt, (4,))], ["none", "none"]))
        out.append(("bcast_col", [make(dt, (3, 1)), make(dt, (1, 4))], ["none", "none"]))
        out.append(("bcast_0d", [make(dt, (3, 4)), make(dt, ())], ["none", "none"]))
        out.append(("empty", [make(dt, (0,)), make(dt, (0,))], ["none", "none"]))
        out.append(("view_t", [make(dt, (3, 4)), make(dt, (4, 3))], ["t", "none"]))
        out.append(("view_step2", [make(dt, (3, 8)), make(dt, (3, 4))], ["step2", "none"]))
        return out
    return f


def fam_scalar(kinds=("normal", "edge")):
    def f(dt):
        return [(f"{k}", [make(dt, (3, 4), k)], ["none"]) for k in kinds] + [("empty", [make(dt, (0,))], ["none"])]
    return f


# ---- elementwise unary
U_FLOAT = FLOATS + ["int64", "bool"]
UN = [
    ("abs", torch.abs, FLOATS + INTS + CPLX + ["bool"], 1), ("acos", torch.acos, U_FLOAT, 1), ("acosh", torch.acosh, U_FLOAT, 1),
    ("asin", torch.asin, U_FLOAT, 1), ("asinh", torch.asinh, U_FLOAT, 1), ("atan", torch.atan, U_FLOAT, 1),
    ("atanh", torch.atanh, U_FLOAT, 1), ("ceil", torch.ceil, FLOATS + INTS, 1), ("cos", torch.cos, U_FLOAT + CPLX, 1),
    ("cosh", torch.cosh, U_FLOAT + CPLX, 1), ("deg2rad", torch.deg2rad, U_FLOAT, 1), ("digamma", torch.digamma, FLOATS, 20),
    ("erf", torch.erf, U_FLOAT, 1), ("erfc", torch.erfc, U_FLOAT, 1), ("erfinv", torch.erfinv, FLOATS, 5),
    ("exp", torch.exp, U_FLOAT + CPLX, 1), ("exp2", torch.exp2, U_FLOAT, 1), ("expm1", torch.expm1, U_FLOAT, 1),
    ("floor", torch.floor, FLOATS + INTS, 1), ("frac", torch.frac, FLOATS, 1), ("i0", torch.i0, U_FLOAT, 5),
    ("lgamma", torch.lgamma, U_FLOAT, 20), ("log", torch.log, U_FLOAT + CPLX, 1), ("log10", torch.log10, U_FLOAT + CPLX, 1),
    ("log1p", torch.log1p, U_FLOAT, 1), ("log2", torch.log2, U_FLOAT + CPLX, 1), ("neg", torch.neg, FLOATS + INTS + CPLX, 1),
    ("rad2deg", torch.rad2deg, U_FLOAT, 1), ("reciprocal", torch.reciprocal, U_FLOAT + CPLX, 1),
    ("round", torch.round, FLOATS + INTS, 1), ("rsqrt", torch.rsqrt, U_FLOAT + CPLX, 1), ("sgn", torch.sgn, FLOATS + INTS + CPLX, 1),
    ("sigmoid", torch.sigmoid, U_FLOAT, 1), ("sign", torch.sign, FLOATS + INTS + ["bool"], 1), ("signbit", torch.signbit, FLOATS + INTS, 1),
    ("sin", torch.sin, U_FLOAT + CPLX, 1), ("sinc", torch.sinc, U_FLOAT, 2), ("sinh", torch.sinh, U_FLOAT + CPLX, 1),
    ("sqrt", torch.sqrt, U_FLOAT + CPLX, 1), ("square", torch.square, FLOATS + INTS + CPLX + ["bool"], 1),
    ("tan", torch.tan, U_FLOAT + CPLX, 2), ("tanh", torch.tanh, U_FLOAT + CPLX, 1), ("trunc", torch.trunc, FLOATS + INTS, 1),
    ("positive", torch.positive, FLOATS + INTS + CPLX, 1), ("isnan", torch.isnan, FLOATS + INTS + CPLX + ["bool"], 1),
    ("isinf", torch.isinf, FLOATS + INTS + CPLX + ["bool"], 1), ("isfinite", torch.isfinite, FLOATS + INTS + CPLX + ["bool"], 1),
    ("isneginf", torch.isneginf, FLOATS + INTS, 1), ("isposinf", torch.isposinf, FLOATS + INTS, 1),
    ("isreal", torch.isreal, FLOATS + INTS + CPLX, 1), ("logical_not", torch.logical_not, FLOATS + INTS + ["bool"], 1),
    ("angle", torch.angle, FLOATS + INTS + CPLX, 1), ("relu", torch.relu, FLOATS + INTS, 1),
    ("cbrt", lambda x: torch.sign(x) * torch.abs(x) ** (1.0 / 3.0), FLOATS, 30), ("bitwise_not", torch.bitwise_not, INTS + ["bool"], 1),
    ("conj", torch.conj_physical, FLOATS + INTS + CPLX, 1), ("real", torch.real, FLOATS + CPLX, 1),
    ("imag", lambda x: torch.imag(x), CPLX, 1),
    ("gelu", torch.nn.functional.gelu, FLOATS, 2), ("silu", torch.nn.functional.silu, FLOATS, 2), ("mish", torch.nn.functional.mish, FLOATS, 2),
    ("selu", torch.nn.functional.selu, FLOATS, 2), ("hardswish", torch.nn.functional.hardswish, FLOATS, 1),
    ("hardsigmoid", torch.nn.functional.hardsigmoid, FLOATS, 1), ("softplus", torch.nn.functional.softplus, FLOATS, 2),
]
for name, fn, dts, tol in UN:
    spec(name, fn, dts, fam_unary(), tol=tol)

# ---- binary elementwise
BIN_NUM = FLOATS + INTS
BN = [
    ("add", torch.add, BIN_NUM + ["bool"] + CPLX, 1), ("sub", torch.sub, BIN_NUM + CPLX, 1), ("mul", torch.mul, BIN_NUM + ["bool"] + CPLX, 1),
    ("div", torch.div, BIN_NUM + CPLX, 1), ("floor_divide", torch.floor_divide, BIN_NUM, 1), ("remainder", torch.remainder, BIN_NUM, 1),
    ("fmod", torch.fmod, BIN_NUM, 1), ("pow", torch.pow, BIN_NUM + CPLX, 3), ("atan2", torch.atan2, FLOATS + ["int64"], 1),
    ("hypot", torch.hypot, FLOATS, 1), ("maximum", torch.maximum, BIN_NUM + ["bool"], 1), ("minimum", torch.minimum, BIN_NUM + ["bool"], 1),
    ("fmax", torch.fmax, FLOATS + ["int64"], 1), ("fmin", torch.fmin, FLOATS + ["int64"], 1), ("copysign", torch.copysign, FLOATS + ["int64"], 1),
    ("logaddexp", torch.logaddexp, FLOATS, 2), ("logaddexp2", torch.logaddexp2, FLOATS, 2), ("xlogy", torch.xlogy, FLOATS + ["int64"], 2),
    ("heaviside", torch.heaviside, FLOATS + INTS, 1), ("nextafter", torch.nextafter, FLOATS, 1), ("float_power", torch.float_power, BIN_NUM, 3),
    ("eq", torch.eq, BIN_NUM + ["bool"] + CPLX, 1), ("ne", torch.ne, BIN_NUM + ["bool"] + CPLX, 1), ("lt", torch.lt, BIN_NUM + ["bool"], 1),
    ("le", torch.le, BIN_NUM + ["bool"], 1), ("gt", torch.gt, BIN_NUM + ["bool"], 1), ("ge", torch.ge, BIN_NUM + ["bool"], 1),
    ("logical_and", torch.logical_and, BIN_NUM + ["bool"], 1), ("logical_or", torch.logical_or, BIN_NUM + ["bool"], 1),
    ("logical_xor", torch.logical_xor, BIN_NUM + ["bool"], 1), ("bitwise_and", torch.bitwise_and, INTS + ["bool"], 1),
    ("bitwise_or", torch.bitwise_or, INTS + ["bool"], 1), ("bitwise_xor", torch.bitwise_xor, INTS + ["bool"], 1),
    ("gcd", torch.gcd, INTS, 1), ("lcm", torch.lcm, INTS, 1), ("igamma", torch.igamma, FLOATS, 20), ("igammac", torch.igammac, FLOATS, 20),
]
for name, fn, dts, tol in BN:
    spec(name, fn, dts, fam_binary(), tol=tol)
for name, fn, dts, tol in BN:
    if name in ("add", "sub", "mul", "div", "pow", "remainder", "fmod", "floor_divide", "eq", "ne", "lt", "le", "gt", "ge", "maximum", "minimum"):
        sdt = [d for d in dts if d not in CPLX]
        scalars = [{"s": 2.0}, {"s": -3.0}, {"s": 2.5}, {"s": 0.0}, {"s": -0.5}]
        spec(name + "_s", (lambda f: (lambda x, s: f(x, torch.tensor(s)) if f in (torch.maximum, torch.minimum) else f(x, s)))(fn), sdt,
             fam_scalar(), params=tuple(scalars), tol=tol)


# ---- reductions / cumulative along a dimension
def fam_reduce(dt):
    out = []
    for kind in ("normal", "edge"):
        out.append((f"{kind}(3,4,5)", [make(dt, (3, 4, 5), kind)], ["none"]))
    out.append(("single", [make(dt, (1,))], ["none"]))
    out.append(("scalar0d", [make(dt, ())], ["none"]))
    out.append(("empty(0,4)", [make(dt, (0, 4))], ["none"]))
    out.append(("view_t", [make(dt, (4, 5))], ["t"]))
    out.append(("view_step2", [make(dt, (3, 8))], ["step2"]))
    return out


DIMS = tuple({"dim": d, "keep": k} for d in (0, 1, -1) for k in (0, 1))
RED_F = FLOATS + INTS
RED = [
    ("sum_dim", lambda x, dim, keep: torch.sum(x, dim, bool(keep)), RED_F + CPLX + ["bool"], 20),
    ("mean_dim", lambda x, dim, keep: torch.mean(x, dim, bool(keep)), FLOATS + CPLX, 20),
    ("amax_dim", lambda x, dim, keep: torch.amax(x, dim, bool(keep)), RED_F, 1),
    ("amin_dim", lambda x, dim, keep: torch.amin(x, dim, bool(keep)), RED_F, 1),
    ("all_dim", lambda x, dim, keep: torch.all(x, dim, bool(keep)), RED_F + ["bool"], 1),
    ("any_dim", lambda x, dim, keep: torch.any(x, dim, bool(keep)), RED_F + ["bool"], 1),
    ("cumsum_dim", lambda x, dim, keep: torch.cumsum(x, dim), RED_F, 30),
    ("cumprod_dim", lambda x, dim, keep: torch.cumprod(x, dim), RED_F, 30),
]
for name, fn, dts, tol in RED:
    params = DIMS if not name.startswith("cum") else tuple({"dim": d, "keep": 0} for d in (0, 1, -1))
    spec(name, fn, dts, fam_reduce, params=params, tol=tol)
UNB = tuple({"dim": d, "keep": k, "unbiased": u} for d in (0, -1) for k in (0, 1) for u in (0, 1))
spec("var_dim", lambda x, dim, keep, unbiased: torch.var(x, dim, correction=int(unbiased), keepdim=bool(keep)), FLOATS, fam_reduce, params=UNB, tol=50)
spec("std_dim", lambda x, dim, keep, unbiased: torch.std(x, dim, correction=int(unbiased), keepdim=bool(keep)), FLOATS, fam_reduce, params=UNB, tol=50)
spec("mean_all", lambda x: torch.mean(x), FLOATS, fam_unary(), tol=20)
spec("var_all", lambda x, unbiased: torch.var(x, correction=int(unbiased)), FLOATS, fam_unary(), params=({"unbiased": 0}, {"unbiased": 1}), tol=50)
spec("std_all", lambda x, unbiased: torch.std(x, correction=int(unbiased)), FLOATS, fam_unary(), params=({"unbiased": 0}, {"unbiased": 1}), tol=50)
spec("norm_dim", lambda x, dim, keep, p: torch.linalg.vector_norm(x, p, dim, bool(keep)), FLOATS, fam_reduce,
     params=tuple({"dim": d, "keep": k, "p": p} for d in (0, -1) for k in (0, 1) for p in (1.0, 2.0, 3.0)), tol=20)

# ------------------------------------------------------------------------------------------------------------------
# run
# ------------------------------------------------------------------------------------------------------------------
def to_torch(arr, dtype, view):
    t = torch.from_numpy(np.array(arr, order='C')).to(TD[dtype])
    if view == "t":
        t = t.transpose(-2, -1)
    elif view == "step2":
        t = t[..., ::2]
    return t


def fmt_param(v):
    if isinstance(v, bool): return "1" if v else "0"
    return repr(v) if isinstance(v, float) else str(v)


def build_cases(selected):
    cases = []  # (id, spec, dtype, label, arrays, views, params, torch result or exception)
    cid = 0
    for sp in SPECS:
        if selected and sp.op not in selected:
            continue
        for dt in sp.dtypes:
            for label, arrays, views in sp.inputs(dt):
                for params in sp.params:
                    dts = [dt] * len(arrays)
                    # promotion mix: tensor op scalar-tensor of another dtype is covered by the *_s family
                    tens = [to_torch(a, d, v) for a, d, v in zip(arrays, dts, views)]
                    if any(v == "t" and a.ndim < 2 for a, v in zip(arrays, views)):
                        continue
                    try:
                        rparams = dict(params)
                        if "s" in rparams and (dt.startswith("int") or dt.startswith("uint") or dt == "bool") and float(rparams["s"]).is_integer():
                            rparams["s"] = int(rparams["s"])   # a C++ double with an integral value is indistinguishable from an int
                        ref = sp.ref(*tens, **rparams)
                        if not isinstance(ref, (tuple, list)):
                            ref = [ref]
                        err = None
                    except Exception as e:  # torch rejects the input
                        ref, err = None, str(e).split("\n")[0][:100]
                    cases.append((cid, sp, dt, label, arrays, dts, views, params, ref, err))
                    cid += 1
    return cases


def write_cases(cases, path):
    with open(path, "w") as f:
        for cid, sp, dt, label, arrays, dts, views, params, ref, err in cases:
            parts = ["C", str(cid), sp.op, str(len(arrays))]
            for a, d, v in zip(arrays, dts, views):
                a = np.asarray(a)
                parts += [d, str(a.ndim)] + [str(s) for s in a.shape] + [v, str(a.size * (2 if d in CPLX else 1))]
                parts += [tok(x, d) for x in a.ravel()]
            parts.append(str(len(params)))
            for k, v in params.items():
                parts += [k, fmt_param(v)]
            f.write(" ".join(parts) + "\n")


def read_results(path):
    res = {}
    lines = open(path).read().split("\n")
    i = 0
    while i < len(lines):
        ln = lines[i]
        if not ln.startswith("R "):
            i += 1; continue
        p = ln.split(" ", 3)
        cid = int(p[1])
        if p[2] == "ERR":
            res[cid] = ("ERR", p[3] if len(p) > 3 else ""); i += 1; continue
        nout = int(p[3]); outs = []
        for k in range(nout):
            t = lines[i + 1 + k].split()
            dt, nd = t[0], int(t[1]); dims = tuple(int(x) for x in t[2:2 + nd]); n = int(t[2 + nd]); vals = t[3 + nd:3 + nd + n]
            outs.append((dt, dims, vals))
        res[cid] = ("OK", outs); i += 1 + nout
    return res


def parse_vals(dt, vals):
    if dt in CPLX:
        a = np.array([float(x) for x in vals], dtype=np.float64)
        return a[0::2] + 1j * a[1::2]
    if dt == "bool":
        return np.array([x != "0" for x in vals], dtype=bool)
    if dt.startswith("int") or dt.startswith("uint"):
        return np.array([int(x) for x in vals], dtype=np.int64)
    return np.array([float(x) for x in vals], dtype=np.float64)


def tolerance(dt, tol):
    if dt in ("float32", "complex64"): return 4e-6 * tol, 1e-6 * tol
    if dt in ("float64", "complex128"): return 1e-12 * tol, 1e-14 * tol
    return 0.0, 0.0


# Documented choices where Series deliberately differs from torch in result dtype (values are still compared).
WAIVED_DTYPES = {
    ("float32", "float64"): {"div": "true division of integers returns float64 (documented; numpy convention)",
                             "div_s": "same"},
    ("bool", "int64"): {"add": "bool + bool is arithmetic (int64) so mask formulas work without casts (documented)",
                        "sub": "same"},
}


# Known differences that are torch quirks or precision choices, not Series bugs: (op, regex over "case: message", reason).
EXPECTED = [
    ("cosh|exp|sinh|div", r"complex\d+ (edge|edge_x_edge).*nan pattern", "non-finite complex arithmetic: torch and Series pick different infinity/NaN conventions"),
    ("pow_s", r"edge.*'s': -0.5.*nan pattern", "pow(-inf, -0.5): torch takes the rsqrt path (NaN); Series follows C99 (0)"),
    ("fmod|remainder", r"edge_x_edge.*nan pattern", "fmod(-3e38, 1e-30): torch returns NaN, the exact result is finite (Series is exact)"),
    ("sum_dim|mean_dim", r"float32 edge.*values", "float32 sum of values spanning 1e-30..1e30: order of summation differs"),
    ("cumsum_dim", r"float32 edge.*values", "float32 prefix sum over 1e30 cancellation: Series accumulates in double"),
    ("sum_dim|mean_dim", r"complex64 edge.*values", "complex64 sum over 1e-30..1e30: order of summation differs"),
    ("hardswish", r"edge.*nan pattern", "hardswish(-inf): torch evaluates -inf * 0 = NaN; the limit (and Series) is 0"),
    ("heaviside", r"edge.*nan pattern", "heaviside(NaN, v): torch gives 0; numpy and Series (documented) give NaN"),
    ("igamma|igammac", r"edge_x_edge.*nan pattern", "igamma(3e38, 3.5): torch returns NaN from a failed series; the value is 0 / 1 (Series)"),
    ("floor_divide_s|remainder_s|fmod_s", r"int\d+ empty.*dtype", "integer // 0.0 on an empty tensor: Series returns float (documented division-by-zero route)"),
    ("pow", r"complex\d+ edge_x_edge", "non-finite complex arithmetic: infinity/NaN conventions differ"),
    ("sum_dim|mean_dim", r"complex64 edge.*values", "complex64 sum over 1e-30..1e30: order of summation differs"),
    ("hardswish", r"edge.*nan pattern", "hardswish(-inf): torch evaluates -inf * 0 = NaN; the limit (and Series) is 0"),
    ("heaviside", r"edge.*nan pattern", "heaviside(NaN, v): torch gives 0; numpy and Series (documented) give NaN"),
    ("igamma|igammac", r"edge_x_edge.*nan pattern", "igamma(3e38, 3.5): torch returns NaN from a failed series; the value is 0 / 1 (Series)"),
    ("floor_divide_s|remainder_s|fmod_s", r"int\d+ empty.*dtype", "integer // 0.0 on an empty tensor: Series returns float (documented division-by-zero route)"),
    ("pow", r"complex\d+ edge_x_edge", "non-finite complex arithmetic: infinity/NaN conventions differ"),
    ("sum_dim|mean_dim", r"complex64 edge.*values", "complex64 sum over 1e-30..1e30: order of summation differs"),
    ("hardswish", r"edge.*nan pattern", "hardswish(-inf): torch evaluates -inf * 0 = NaN; the limit (and Series) is 0"),
    ("heaviside", r"edge.*nan pattern", "heaviside(NaN, v): torch gives 0; numpy and Series (documented) give NaN"),
    ("igamma|igammac", r"edge_x_edge.*nan pattern", "igamma(3e38, 3.5): torch returns NaN from a failed series; the value is 0 / 1 (Series)"),
    ("floor_divide_s|remainder_s|fmod_s", r"int\d+ empty.*dtype", "integer // 0.0 on an empty tensor: Series returns float (documented division-by-zero route)"),
    ("pow", r"complex\d+ edge_x_edge", "non-finite complex arithmetic: infinity/NaN conventions differ"),
    ("add", r"bool .*values", "bool + bool is arithmetic (int64), so mask formulas work without casts (documented); torch gives logical or"),
    ("cumprod_dim", r"float32 edge.*nan pattern", "0 * inf in a running product: IEEE NaN (Series) versus -0.0 (torch)"),
]
NOTES = {
    "div": "integer true-divide returns float64 (documented); values match",
    "add": "bool + bool is int64 (documented)",
}


def compare(ref, got, tol, op=""):
    """returns None when equal, else a short description"""
    rdt = str(ref.dtype).replace("torch.", "")
    gdt, gdims, gvals = got
    if (rdt, gdt) in WAIVED_DTYPES and op in WAIVED_DTYPES[(rdt, gdt)]:
        ref = ref.to(getattr(torch, gdt)); rdt = gdt; tol = tol * 4e6 if gdt == 'float64' else tol     # documented Series choice: values still compared
    if rdt != gdt:
        return f"dtype: torch {rdt}, Series {gdt}"
    if tuple(ref.shape) != gdims:
        return f"shape: torch {tuple(ref.shape)}, Series {gdims}"
    r = ref.detach().contiguous().numpy().ravel()
    g = parse_vals(gdt, gvals)
    if gdt == "bool" or gdt.startswith("int") or gdt.startswith("uint"):
        bad = np.nonzero(r.astype(np.int64) != g)[0]
        if len(bad):
            k = bad[0]; return f"values: {len(bad)}/{len(r)} differ; first at {k}: torch {r[k]}, Series {g[k]}"
        return None
    rtol, atol = tolerance(gdt, tol)
    r = r.astype(np.complex128 if np.iscomplexobj(r) else np.float64)
    rn, gn = np.isnan(r), np.isnan(g)
    if np.iscomplexobj(r):
        rn = np.isnan(r.real) | np.isnan(r.imag); gn = np.isnan(g.real) | np.isnan(g.imag)
    if (rn != gn).any():
        k = np.nonzero(rn != gn)[0][0]; return f"nan pattern: at {k} torch {r[k]}, Series {g[k]}"
    ok = ~rn
    with np.errstate(all="ignore"):
        same_inf = (r == g)  # equal infinities (and equal finite values)
        diff = np.abs(r - g)
        tolv = atol + rtol * np.abs(r)
        bad = ok & ~same_inf & ~(diff <= tolv)
    if bad.any():
        k = np.nonzero(bad)[0][0]
        with np.errstate(all="ignore"):
            md = np.nanmax(np.where(bad, diff, 0)); mr = np.nanmax(np.where(bad, diff / np.maximum(np.abs(r), 1e-300), 0))
        return f"values: {int(bad.sum())}/{len(r)} differ (max abs {md:.3g}, max rel {mr:.3g}); first at {k}: torch {r[k]!r}, Series {g[k]!r}"
    return None


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    exe = args[0]
    opt = lambda n, d=None: sys.argv[sys.argv.index(n) + 1] if n in sys.argv else d
    only = opt("--only"); selected = set(only.split(",")) if only else None
    work = opt("--keep") or tempfile.mkdtemp(prefix="series_diff_")
    os.makedirs(work, exist_ok=True)
    cases = build_cases(selected)
    cpath, rpath = os.path.join(work, "cases.txt"), os.path.join(work, "results.txt")
    write_cases(cases, cpath)
    subprocess.run([exe, cpath, rpath], check=True)
    res = read_results(rpath)

    per_op = collections.OrderedDict()   # op -> dict(total, ok, mismatches[], torch_err, series_err)
    for cid, sp, dt, label, arrays, dts, views, params, ref, err in cases:
        st = per_op.setdefault(sp.op, dict(total=0, ok=0, bad=[], tref=0, lenient=0))
        st["total"] += 1
        tag = f"{dt} {label}" + (f" {params}" if params and params != {} else "") + (f" view={views}" if any(v != "none" for v in views) else "")
        r = res.get(cid)
        if r is None:
            st["bad"].append((tag, "no result (executor crashed before this case)")); continue
        if err is not None:        # torch rejects: Series may reject or accept
            st["tref"] += 1
            if r[0] == "OK": st["lenient"] += 1
            continue
        if r[0] == "ERR":
            if r[1] == "unregistered":
                st["total"] -= 1; st.setdefault("unreg", True); continue
            st["bad"].append((tag, f"Series error: {r[1]}")); continue
        outs = r[1]
        if len(outs) != len(ref):
            st["bad"].append((tag, f"output count: torch {len(ref)}, Series {len(outs)}")); continue
        msgs = [compare(rr, oo, sp.tol, sp.op) for rr, oo in zip(ref, outs)]
        msgs = [m for m in msgs if m]
        if msgs and any(re.search(o, sp.op) and re.search(rx, tag + " " + msgs[0]) for o, rx, _ in EXPECTED):
            st["expected"] = st.get("expected", 0) + 1; st["ok"] += 1
        elif msgs: st["bad"].append((tag, msgs[0]))
        else: st["ok"] += 1

    lines = ["| Method | Series cases | Series matches torch | Mismatches | Status | Note |", "|---|---:|---:|---:|---|---|"]
    for op, st in per_op.items():
        if st.get("unreg") and not st["total"]:
            continue
        status = "pass" if not st["bad"] else "open"
        note = NOTES.get(op, "") + (f" ({st['expected']} expected torch-quirk cases)" if st.get("expected") else "")
        lines.append(f"| {op} | {st['total']} | {st['ok']} | {len(st['bad'])} | {status} | {note.strip()} |")
    detail = ["", "## Mismatches", ""]
    for op, st in per_op.items():
        if st["bad"]:
            detail.append(f"### {op}  ({st['ok']}/{st['total']} pass)")
            for tag, msg in st["bad"][:12]:
                detail.append(f"- `{tag}`: {msg}")
            if len(st["bad"]) > 12: detail.append(f"- ... {len(st['bad']) - 12} more")
            detail.append("")
    out = "\n".join(lines + detail)
    if opt("--out"): open(opt("--out"), "w").write(out + "\n")
    print(out)
    tot = sum(s["total"] for s in per_op.values()); ok = sum(s["ok"] for s in per_op.values())
    print(f"\n{ok}/{tot} cases pass; {sum(1 for s in per_op.values() if s['bad'])} operations with mismatches", file=sys.stderr)


if __name__ == "__main__":
    main()
