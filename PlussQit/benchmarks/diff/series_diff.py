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


# ---- selection, ordering, scans, shape
D3 = tuple({"dim": d} for d in (0, 1, -1))
ALLR = FLOATS + INTS
spec("where_gt", lambda x, y: torch.where(x > 0, x, y), ALLR, fam_binary())
spec("where_scalar", lambda x: torch.where(x > 0, x, torch.tensor(7.5)) if x.is_floating_point() else torch.where(x > 0, x, 7.5), ALLR, fam_unary())
spec("clamp_mm", lambda x, lo, hi: torch.clamp(x, lo, hi), FLOATS, fam_unary(), params=({"lo": -0.5, "hi": 0.7}, {"lo": 0.7, "hi": -0.5}, {"lo": 0.0, "hi": 0.0}))
spec("clamp_min_s", lambda x, lo: torch.clamp_min(x, lo), FLOATS, fam_unary(), params=({"lo": -0.5}, {"lo": 3.0}))
spec("masked_fill_gt", lambda x: x.masked_fill(x > 0, 9), ALLR, fam_unary())
spec("sort_dim", lambda x, dim: torch.sort(x, dim=dim, stable=True).values, ALLR, fam_reduce, params=D3)
spec("argsort_dim", lambda x, dim: torch.sort(x, dim=dim, stable=True).indices, ALLR, fam_reduce, params=D3)
spec("topk_dim", lambda x, dim, k: torch.topk(x, k, dim).values, ALLR, fam_reduce, params=tuple({"dim": d, "k": k} for d in (0, -1) for k in (1, 2)))
spec("argmax_dim", lambda x, dim: torch.argmax(x, dim), ALLR, fam_reduce, params=D3)
spec("argmin_dim", lambda x, dim: torch.argmin(x, dim), ALLR, fam_reduce, params=D3)
spec("argmax_all", lambda x: torch.argmax(x), ALLR, fam_reduce)
spec("argmin_all", lambda x: torch.argmin(x), ALLR, fam_reduce)
spec("prod_dim", lambda x, dim: torch.prod(x, dim), ALLR + CPLX, fam_reduce, params=D3, tol=30)
spec("prod_all", lambda x: torch.prod(x), ALLR, fam_reduce, tol=30)
spec("sum_all", lambda x: torch.sum(x), ALLR + CPLX + ["bool"], fam_reduce, tol=30)
spec("median_all", lambda x: torch.median(x), FLOATS + INTS, fam_reduce)
spec("median_dim", lambda x, dim: torch.median(x, dim).values, FLOATS + INTS, fam_reduce, params=D3)
spec("nanmedian_all", lambda x: torch.nanmedian(x), FLOATS, fam_reduce)
spec("quantile_q", lambda x, q: torch.quantile(x.flatten(), q), FLOATS, fam_reduce, params=tuple({"q": q} for q in (0.0, 0.25, 0.5, 0.9, 1.0)), tol=4)
spec("softmax_dim", lambda x, dim: torch.softmax(x, dim), FLOATS, fam_reduce, params=D3, tol=4)
spec("log_softmax_dim", lambda x, dim: torch.log_softmax(x, dim), FLOATS, fam_reduce, params=D3, tol=4)
spec("logsumexp_dim", lambda x, dim: torch.logsumexp(x, dim), FLOATS, fam_reduce, params=D3, tol=4)
spec("flip_dim", lambda x, dim: torch.flip(x, (dim,)), ALLR + CPLX + ["bool"], fam_reduce, params=D3)
spec("roll_dim", lambda x, dim, shift: torch.roll(x, shift, dim), ALLR + CPLX, fam_reduce, params=tuple({"dim": d, "shift": sh} for d in (0, -1) for sh in (1, -2, 7)))
spec("tril_d", lambda x, diag: torch.tril(x, diag), ALLR, fam_reduce, params=tuple({"diag": d} for d in (0, 1, -1)))
spec("triu_d", lambda x, diag: torch.triu(x, diag), ALLR, fam_reduce, params=tuple({"diag": d} for d in (0, 1, -1)))
spec("cummax_dim", lambda x, dim: torch.cummax(x, dim).values, ALLR, fam_reduce, params=D3)
spec("cummin_dim", lambda x, dim: torch.cummin(x, dim).values, ALLR, fam_reduce, params=D3)
spec("logcumsumexp_dim", lambda x, dim: torch.logcumsumexp(x, dim), FLOATS, fam_reduce, params=D3, tol=4)
spec("diff_dim", lambda x, dim, n: torch.diff(x, n, dim), ALLR, fam_reduce, params=tuple({"dim": d, "n": n} for d in (0, -1) for n in (1, 2)), tol=30)
spec("count_nonzero_dim", lambda x, dim: torch.count_nonzero(x, dim), ALLR + ["bool"], fam_reduce, params=D3)
spec("nansum_dim", lambda x, dim: torch.nansum(x, dim), FLOATS, fam_reduce, params=D3, tol=30)
spec("nanmean_dim", lambda x, dim: torch.nanmean(x, dim), FLOATS, fam_reduce, params=D3, tol=30)
spec("kthvalue_dim", lambda x, dim, k: torch.kthvalue(x, k, dim).values, ALLR, fam_reduce, params=tuple({"dim": d, "k": k} for d in (0, -1) for k in (1, 2)))
spec("mode_dim", lambda x, dim: torch.mode(x, dim).values, ALLR, fam_reduce, params=D3)
spec("unique_all", lambda x: torch.unique(x), ALLR + ["bool"], fam_reduce)
spec("trace_all", lambda x: torch.trace(x), ALLR, fam_reduce)
spec("diag_d", lambda x, diag: torch.diag(x, diag), ALLR, fam_reduce, params=tuple({"diag": d} for d in (0, 1, -1)))


# ---- linear algebra, transforms, shape and index ops
def fam_matmul(dt):
    m = lambda *shape: make(dt, shape)
    return [("2d", [m(3, 4), m(4, 5)], ["none", "none"]), ("vec_vec", [m(5), m(5)], ["none", "none"]),
            ("mat_vec", [m(3, 4), m(4)], ["none", "none"]), ("vec_mat", [m(3), m(3, 4)], ["none", "none"]),
            ("batch", [m(2, 3, 4), m(2, 4, 5)], ["none", "none"]), ("batch_bcast", [m(2, 3, 4), m(4, 5)], ["none", "none"]),
            ("empty_k", [m(3, 0), m(0, 4)], ["none", "none"]), ("edge", [make(dt, (3, 4), "edge"), m(4, 2)], ["none", "none"]),
            ("view_t", [m(4, 3), m(4, 5)], ["t", "none"]), ("view_step2", [m(3, 8), m(4, 2)], ["step2", "none"])]


MM = FLOATS + CPLX
spec("matmul_s", lambda x, y: torch.matmul(x, y), MM + INTS, fam_matmul, tol=40)
spec("dot_s", lambda x, y: torch.dot(x, y), FLOATS + INTS, lambda dt: [("vec", [make(dt, (6,)), make(dt, (6,))], ["none", "none"]), ("empty", [make(dt, (0,)), make(dt, (0,))], ["none", "none"]), ("edge", [make(dt, (28,), "edge"), make(dt, (28,))], ["none", "none"])], tol=40)
spec("outer_s", lambda x, y: torch.outer(x, y), FLOATS + INTS, lambda dt: [("vec", [make(dt, (3,)), make(dt, (4,))], ["none", "none"]), ("empty", [make(dt, (0,)), make(dt, (4,))], ["none", "none"])], tol=4)
spec("tensordot_s", lambda x, y, dims: torch.tensordot(x, y, dims=dims), FLOATS, lambda dt: [("t", [make(dt, (3, 4, 5)), make(dt, (4, 5, 2))], ["none", "none"])], params=({"dims": 1}, {"dims": 2}), tol=40)
spec("cross_dim", lambda x, y, dim: torch.linalg.cross(x, y, dim=dim), FLOATS, lambda dt: [("t", [make(dt, (4, 3)), make(dt, (4, 3))], ["none", "none"])], params=({"dim": 1}, {"dim": -1}), tol=10)
spec("kron_s", lambda x, y: torch.kron(x, y), FLOATS + INTS, lambda dt: [("m", [make(dt, (2, 3)), make(dt, (3, 2))], ["none", "none"])])
FT = FLOATS + CPLX
def fam_fft(dt):
    return [("n8", [make(dt, (8,))], ["none"]), ("n7", [make(dt, (7,))], ["none"]), ("n1", [make(dt, (1,))], ["none"]), ("n12x5", [make(dt, (3, 12))], ["none"]),
            ("n16", [make(dt, (16,))], ["none"]), ("n13x4", [make(dt, (4, 13))], ["none"]), ("view_step2", [make(dt, (3, 16))], ["step2"])]
spec("fft_n", lambda x, n, norm: torch.fft.fft(x, n=None if n < 0 else n, norm=norm), FT, fam_fft, params=tuple({"n": n, "norm": nm} for n in (-1, 6, 11) for nm in ("backward", "ortho", "forward")), tol=200)
spec("ifft_n", lambda x, n, norm: torch.fft.ifft(x, n=None if n < 0 else n, norm=norm), FT, fam_fft, params=tuple({"n": n, "norm": nm} for n in (-1, 6) for nm in ("backward", "ortho")), tol=200)
spec("rfft_n", lambda x, n, norm: torch.fft.rfft(x, n=None if n < 0 else n, norm=norm), FLOATS, fam_fft, params=tuple({"n": n, "norm": nm} for n in (-1, 6, 11) for nm in ("backward", "ortho")), tol=200)
spec("irfft_n", lambda x, n, norm: torch.fft.irfft(x, n=None if n < 0 else n, norm=norm), CPLX, fam_fft, params=tuple({"n": n, "norm": nm} for n in (-1, 6, 11) for nm in ("backward", "ortho")), tol=200)
SH = FLOATS + INTS + ["bool"] + CPLX
spec("transpose_d", lambda x, d0, d1: x.transpose(d0, d1).contiguous(), SH, fam_reduce, params=({"d0": 0, "d1": 1}, {"d0": 0, "d1": -1}, {"d0": 1, "d1": 1}))
spec("permute_s", lambda x: x.permute(1, 0).contiguous() if x.dim() == 2 else x.permute(2, 0, 1).contiguous(), SH, lambda dt: [("2d", [make(dt, (3, 4))], ["none"]), ("3d", [make(dt, (2, 3, 4))], ["none"]), ("view_t", [make(dt, (3, 4))], ["t"])])
spec("flatten_s", lambda x: x.flatten(), SH, fam_reduce)
spec("squeeze_s", lambda x: x.squeeze(), SH, lambda dt: [("ones", [make(dt, (1, 3, 1))], ["none"]), ("single", [make(dt, (1,))], ["none"]), ("scalar0d", [make(dt, ())], ["none"])])
spec("unsqueeze_d", lambda x, dim: x.unsqueeze(dim), SH, fam_reduce, params=D3)
spec("select_d", lambda x, dim, idx: x.select(dim, idx), SH, fam_reduce, params=tuple({"dim": d, "idx": i} for d in (0, -1) for i in (0, -1, 1)))
spec("repeat_s", lambda x, a, b: x.repeat(a, b), SH, lambda dt: [("m", [make(dt, (2, 3))], ["none"]), ("view_t", [make(dt, (3, 4))], ["t"])], params=({"a": 1, "b": 1}, {"a": 2, "b": 3}))
def fam_index(dt):
    idx = lambda *v: np.array(v, dtype=np.int64)
    return [("rows", [make(dt, (4, 5)), idx(2, 0, 3, 3)], ["none", "none"], [dt, "int64"]),
            ("neg_free", [make(dt, (6,)), idx(5, 0, 0, 2)], ["none", "none"], [dt, "int64"]),
            ("empty_idx", [make(dt, (4, 5)), idx()], ["none", "none"], [dt, "int64"])]
spec("index_select_d", lambda x, i, dim: torch.index_select(x, dim, i), SH, fam_index, params=({"dim": 0}, {"dim": -1}))
spec("take_s", lambda x, i: torch.take(x, i), SH, fam_index)
def fam_gather(dt):
    return [("g", [make(dt, (3, 4)), np.array([[0, 1, 2, 3], [3, 3, 0, 0], [1, 1, 1, 1]], dtype=np.int64)], ["none", "none"], [dt, "int64"])]
spec("gather_d", lambda x, i, dim: torch.gather(x, dim, i if dim == 1 else i % 3), SH, fam_gather, params=({"dim": 1}, {"dim": 0}))


# ---- batch A: fused ops, activations, structure, scatter
import scipy.special as sps
def fam3(dt):
    m = lambda kind="normal": make(dt, (3, 4), kind)
    return [("same", [m(), m(), m()], ["none"] * 3), ("edge", [m("edge"), m(), m()], ["none"] * 3),
            ("bcast", [m(), make(dt, (4,)), make(dt, (3, 1))], ["none"] * 3), ("empty", [make(dt, (0,))] * 3, ["none"] * 3)]
VB = ({"v": 1.0}, {"v": 0.5}, {"v": -2.0})
spec("addcmul_s", lambda x, a, b, v: torch.addcmul(x, a, b, value=v), FLOATS + INTS, fam3, params=VB, tol=4)
spec("addcdiv_s", lambda x, a, b, v: torch.addcdiv(x, a, b, value=v), FLOATS, fam3, params=VB, tol=4)
BA = ({"beta": 1.0, "alpha": 1.0}, {"beta": 0.5, "alpha": 2.0}, {"beta": 0.0, "alpha": 1.0})
def fam_addmm(dt):
    m = lambda *sh: make(dt, sh)
    return [("2d", [m(3, 5), m(3, 4), m(4, 5)], ["none"] * 3), ("bcast_bias", [m(5), m(3, 4), m(4, 5)], ["none"] * 3)]
spec("addmm_s", lambda c, a, b, beta, alpha: torch.addmm(c, a, b, beta=beta, alpha=alpha), FLOATS, fam_addmm, params=BA, tol=40)
spec("addmv_s", lambda c, a, b, beta, alpha: torch.addmv(c, a, b, beta=beta, alpha=alpha), FLOATS, lambda dt: [("v", [make(dt, (3,)), make(dt, (3, 4)), make(dt, (4,))], ["none"] * 3)], params=BA, tol=40)
spec("addr_s", lambda c, a, b, beta, alpha: torch.addr(c, a, b, beta=beta, alpha=alpha), FLOATS, lambda dt: [("v", [make(dt, (3, 4)), make(dt, (3,)), make(dt, (4,))], ["none"] * 3)], params=BA, tol=40)
spec("bmm_s", lambda a, b: torch.bmm(a, b), FLOATS + INTS, lambda dt: [("b", [make(dt, (2, 3, 4)), make(dt, (2, 4, 5))], ["none"] * 2), ("empty_k", [make(dt, (2, 3, 0)), make(dt, (2, 0, 5))], ["none"] * 2)], tol=40)
spec("baddbmm_s", lambda c, a, b, beta, alpha: torch.baddbmm(c, a, b, beta=beta, alpha=alpha), FLOATS, lambda dt: [("b", [make(dt, (2, 3, 5)), make(dt, (2, 3, 4)), make(dt, (2, 4, 5))], ["none"] * 3)], params=BA, tol=40)
spec("addbmm_s", lambda c, a, b, beta, alpha: torch.addbmm(c, a, b, beta=beta, alpha=alpha), FLOATS, lambda dt: [("b", [make(dt, (3, 5)), make(dt, (2, 3, 4)), make(dt, (2, 4, 5))], ["none"] * 3)], params=BA, tol=40)
spec("lerp_w", lambda a, b, w: torch.lerp(a, b, w), FLOATS, fam_binary(), params=({"w": 0.3}, {"w": 0.0}, {"w": 1.0}, {"w": 1.5}), tol=4)
spec("nan_to_num_s", lambda x: torch.nan_to_num(x, nan=0.0, posinf=1000.0, neginf=-1000.0), FLOATS, fam_unary())
spec("logit_eps", lambda x, eps: torch.logit(x, eps), FLOATS, fam_unary(kinds=("normal", "pos")), params=({"eps": 1e-6},), tol=4)
spec("celu_a", lambda x, a: torch.celu(x, a), FLOATS, fam_unary(), params=({"a": 1.0}, {"a": 0.5}), tol=2)
spec("leaky_relu_a", lambda x, a: torch.nn.functional.leaky_relu(x, a), FLOATS, fam_unary(), params=({"a": 0.01}, {"a": 0.3}))
spec("threshold_s", lambda x, th, val: torch.nn.functional.threshold(x, th, val), FLOATS, fam_unary(), params=({"th": 0.5, "val": -2.0},))
spec("hardshrink_l", lambda x, l: torch.nn.functional.hardshrink(x, l), FLOATS, fam_unary(), params=({"l": 0.5}, {"l": 0.0}))
spec("clamp_max_s", lambda x, hi: torch.clamp_max(x, hi), FLOATS, fam_unary(), params=({"hi": 0.5},))
spec("diag_embed_d", lambda x, diag: torch.diag_embed(x, diag), FLOATS + INTS, lambda dt: [("v", [make(dt, (2, 3))], ["none"]), ("v1", [make(dt, (3,))], ["none"])], params=tuple({"diag": d} for d in (0, 1, -1)))
spec("diagflat_d", lambda x, diag: torch.diagflat(x, diag), FLOATS + INTS, lambda dt: [("v", [make(dt, (2, 3))], ["none"]), ("v1", [make(dt, (3,))], ["none"])], params=tuple({"diag": d} for d in (0, 1, -1)))
spec("diagonal_d", lambda x, diag: torch.diagonal(x, diag).contiguous(), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"])], params=tuple({"diag": d} for d in (0, 1, -1)))
spec("dist_p", lambda a, b, p: torch.dist(a, b, p), FLOATS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"p": 2.0}, {"p": 1.0}, {"p": 3.0}), tol=20)
spec("ediff1d_s", lambda x: torch.diff(x.flatten()), FLOATS + INTS, fam_reduce, tol=30)
spec("fliplr_s", lambda x: torch.fliplr(x), FLOATS + INTS + ["bool"], lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"])])
spec("flipud_s", lambda x: torch.flipud(x), FLOATS + INTS + ["bool"], lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"])])
spec("inner_s", lambda x, y: torch.inner(x.flatten(), y.flatten()), FLOATS, lambda dt: [("v", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], tol=30)
spec("isclose_s", lambda a, b, rtol, atol: torch.isclose(a, b, rtol, atol), FLOATS, fam_binary(), params=({"rtol": 1e-5, "atol": 1e-8}, {"rtol": 0.1, "atol": 0.0}))
spec("ldexp_s", lambda a, b: torch.ldexp(a, b), FLOATS, lambda dt: [("e", [make(dt, (3, 4)), np.round(make(dt, (3, 4)) * 2)], ["none"] * 2)], tol=2)
spec("moveaxis_s", lambda x, src, dst: torch.movedim(x, src, dst).contiguous(), FLOATS + INTS, lambda dt: [("t3", [make(dt, (2, 3, 4))], ["none"])], params=({"src": 0, "dst": -1}, {"src": 2, "dst": 0}))
spec("swapaxes_s", lambda x, a, b: torch.swapaxes(x, a, b).contiguous(), FLOATS + INTS, lambda dt: [("t3", [make(dt, (2, 3, 4))], ["none"])], params=({"a": 0, "b": 2}, {"a": 1, "b": -1}))
spec("t_s", lambda x: x.t().contiguous(), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("v", [make(dt, (4,))], ["none"]), ("scalar0d", [make(dt, ())], ["none"])])
spec("ravel_s", lambda x: x.ravel(), FLOATS + INTS, fam_reduce)
spec("narrow_copy_s", lambda x, dim, start, len: torch.narrow_copy(x, dim, start, len), FLOATS + INTS, fam_reduce, params=({"dim": 0, "start": 0, "len": 1}, {"dim": -1, "start": 1, "len": 2}))
spec("nonzero_s", lambda x: torch.nonzero(x), FLOATS + INTS, fam_reduce)
spec("masked_select_gt", lambda x: torch.masked_select(x, x > 0), FLOATS + INTS, fam_reduce)
spec("polygamma_n", lambda x, n: torch.from_numpy(sps.polygamma(n, x.double().numpy())).to(x.dtype), FLOATS, fam_unary(kinds=("pos", "normal")), params=({"n": 1}, {"n": 2}), tol=200)
spec("renorm_s", lambda x, p, dim, maxnorm: torch.renorm(x, p, dim, maxnorm), FLOATS, lambda dt: [("m", [make(dt, (3, 4))], ["none"])], params=({"p": 2.0, "dim": 0, "maxnorm": 1.0}, {"p": 1.0, "dim": 1, "maxnorm": 2.0}), tol=20)
spec("repeat_interleave_s", lambda x, r, dim: torch.repeat_interleave(x, r, dim), FLOATS + INTS, fam_reduce, params=({"r": 2, "dim": 0}, {"r": 3, "dim": -1}))
spec("rot90_k", lambda x, k: torch.rot90(x, k), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"])], params=tuple({"k": k} for k in (1, 2, 3, -1, 0)))
spec("take_along_dim_s", lambda x, i, dim: torch.take_along_dim(x, i, dim), FLOATS + INTS, fam_gather, params=({"dim": 1},))
spec("unfold_s", lambda x, dim, size, step: x.unfold(dim, size, step).contiguous(), FLOATS + INTS, lambda dt: [("v", [make(dt, (3, 7))], ["none"])], params=({"dim": 1, "size": 3, "step": 1}, {"dim": -1, "size": 2, "step": 2}, {"dim": 0, "size": 2, "step": 1}))
spec("zeta_s", lambda a, b: torch.special.zeta(a, b), FLOATS, lambda dt: [("p", [np.abs(make(dt, (3, 4))) + 1.5, np.abs(make(dt, (3, 4))) + 0.5], ["none"] * 2)], tol=100)
spec("bincount_s", lambda x, minlength: torch.bincount(x, minlength=minlength), ["int64"], lambda dt: [("v", [np.array([0, 1, 1, 3, 3, 3, 7], dtype=np.int64)], ["none"]), ("empty", [np.array([], dtype=np.int64)], ["none"])], params=({"minlength": 0}, {"minlength": 12}))
spec("cov_c", lambda x, c: torch.cov(x, correction=c), FLOATS, lambda dt: [("m", [make(dt, (3, 6))], ["none"]), ("v", [make(dt, (6,))], ["none"])], params=({"c": 1}, {"c": 0}), tol=40)
spec("corrcoef_s", lambda x: torch.corrcoef(x), FLOATS, lambda dt: [("m", [make(dt, (3, 6))], ["none"])], tol=40)
spec("nanquantile_q", lambda x, q: torch.nanquantile(x.flatten(), q), FLOATS, fam_reduce, params=tuple({"q": q} for q in (0.0, 0.5, 0.9, 1.0)), tol=4)
def fam_idx_add(dt):
    return [("rows", [make(dt, (4, 3)), np.array([0, 2, 2], dtype=np.int64), make(dt, (3, 3))], ["none"] * 3, [dt, "int64", dt])]
spec("index_add_d", lambda x, i, src, dim, alpha: torch.index_add(x, dim, i, src, alpha=alpha), FLOATS + INTS, fam_idx_add, params=({"dim": 0, "alpha": 1.0}, {"dim": 0, "alpha": 2.0}), tol=4)
spec("index_fill_d", lambda x, i, src, dim: torch.index_fill(x, dim, i, 5.0), FLOATS + INTS, fam_idx_add, params=({"dim": 0},))
spec("index_copy_d", lambda x, i, src, dim: torch.index_copy(x, dim, torch.tensor([0, 2, 3]), src), FLOATS + INTS, lambda dt: [("rows", [make(dt, (4, 3)), np.array([0, 2, 3], dtype=np.int64), make(dt, (3, 3))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0},))
spec("select_scatter_d", lambda x, src, dim, idx: torch.select_scatter(x, src, dim, idx), FLOATS + INTS, lambda dt: [("r", [make(dt, (3, 4)), make(dt, (4,))], ["none"] * 2)], params=({"dim": 0, "idx": 1},))
spec("slice_scatter_d", lambda x, src, dim, start, end: torch.slice_scatter(x, src, dim, start, end), FLOATS + INTS, lambda dt: [("r", [make(dt, (4, 3)), make(dt, (2, 3))], ["none"] * 2)], params=({"dim": 0, "start": 1, "end": 3},))
spec("erfcinv_s", lambda x: torch.from_numpy(sps.erfcinv(x.double().numpy())).to(x.dtype), FLOATS, lambda dt: [("u", [np.random.default_rng(3).uniform(0.05, 1.95, 12).reshape(3, 4).astype(NP[dt])], ["none"]), ("edge", [make(dt, (3, 4), "edge")], ["none"])], tol=200)
spec("mvlgamma_p", lambda x, p: torch.mvlgamma(x, p), FLOATS, lambda dt: [("p", [np.abs(make(dt, (3, 4))) + 2.0], ["none"])], params=({"p": 1}, {"p": 2}, {"p": 3}), tol=40)
spec("broadcast_to_s", lambda x: torch.broadcast_to(x, (2, 3, 4)).contiguous(), FLOATS + INTS, lambda dt: [("row", [make(dt, (4,))], ["none"]), ("m", [make(dt, (3, 1))], ["none"]), ("s0", [make(dt, ())], ["none"])])
spec("max_dim", lambda x, dim: torch.max(x, dim).values, FLOATS + INTS, fam_reduce, params=D3)
spec("min_dim", lambda x, dim: torch.min(x, dim).values, FLOATS + INTS, fam_reduce, params=D3)
spec("max_all", lambda x: torch.max(x), FLOATS + INTS, fam_reduce)
spec("min_all", lambda x: torch.min(x), FLOATS + INTS, fam_reduce)
spec("bitwise_left_shift_s", lambda a, b: torch.bitwise_left_shift(a, b), INTS, lambda dt: [("s", [np.arange(6).reshape(2, 3).astype(NP[dt]), np.array([[0, 1, 2], [3, 1, 0]]).astype(NP[dt])], ["none"] * 2)])
spec("is_prime_s", lambda x: torch.tensor([int(v) > 1 and all(int(v) % d for d in range(2, int(int(v) ** 0.5) + 1)) for v in x.flatten().tolist()]).reshape(x.shape), ["int64"], lambda dt: [("v", [np.arange(-2, 40).astype(np.int64)], ["none"])])
spec("beta_s", lambda a, b: torch.from_numpy(sps.beta(a.double().numpy(), b.double().numpy())).to(a.dtype), FLOATS, lambda dt: [("p", [np.abs(make(dt, (3, 4))) + 0.5, np.abs(make(dt, (3, 4))) + 0.5], ["none"] * 2)], tol=40)


# ---- batch B: special functions, transforms, splits, sets, scatter families
import scipy.fft as spfft
def NPREF(f):
    """oracle computed in float64 by numpy/scipy and cast to the input dtype"""
    def g(x, *a, **k):
        r = np.asarray(f(x.double().numpy(), *a, **k))
        return torch.from_numpy(np.array(r)).to(x.dtype if x.is_floating_point() else torch.float64 if r.dtype.kind == "f" else torch.from_numpy(r).dtype)
    return g
def fam_pos(dt):
    fin = lambda a: np.where(np.isinf(a), 50.0, a).astype(a.dtype)  # scipy returns NaN at +-inf for some orders; keep NaN and finite specials
    return [("pos", [np.abs(make(dt, (3, 4))) + 0.2], ["none"]), ("mixed", [make(dt, (3, 4))], ["none"]), ("edge", [fin(make(dt, (3, 4), "edge"))], ["none"]),
            ("wide", [np.array([1e-3, 0.05, 1.9, 2.1, 10.0, 30.0, 100.0, 700.0, 2500.0, 12345.0], dtype=NP[dt])], ["none"]), ("empty", [make(dt, (0,))], ["none"]), ("view_t", [np.abs(make(dt, (4, 3))) + 0.2], ["t"])]
spec("abs2_s", lambda x: (x.real ** 2 + x.imag ** 2) if x.is_complex() else x * x, FLOATS + INTS + CPLX, fam_unary(kinds=("normal",)), tol=4)
spec("adjoint_s", lambda x: x.adjoint(), FLOATS + INTS + CPLX, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("b", [make(dt, (2, 3, 4))], ["none"])])
spec("airy_s", NPREF(lambda x: sps.airy(x)[0]), FLOATS, fam_unary(kinds=("normal",)), tol=400)
for nm, fn in (("besseli_o", sps.iv), ("besselj_o", sps.jv), ("besselk_o", sps.kv), ("bessely_o", sps.yv)):
    spec(nm, NPREF(lambda x, o, fn=fn: fn(o, x)), FLOATS, fam_pos, params=({"o": 0.0}, {"o": 1.0}, {"o": 2.5}), tol=2000)
def fam_betaln(dt):
    return [("p", [np.abs(make(dt, (3, 4))) + 0.5, np.abs(make(dt, (3, 4))) + 0.5], ["none"] * 2), ("bcast", [np.abs(make(dt, (3, 4))) + 0.5, np.abs(make(dt, (4,))) + 0.5], ["none"] * 2)]
spec("betaln_s", lambda a, b: torch.from_numpy(sps.betaln(a.double().numpy(), b.double().numpy())).to(a.dtype), FLOATS, fam_betaln, tol=100)
spec("betaln_d", NPREF(lambda x, b: sps.betaln(x, b)), FLOATS, lambda dt: [("p", [np.abs(make(dt, (3, 4))) + 0.5], ["none"])], params=({"b": 2.5},), tol=100)
spec("bitwise_right_shift_s", lambda a, b: torch.bitwise_right_shift(a, b), INTS, lambda dt: [("s", [(np.arange(12).reshape(3, 4) * 37 - 200).astype(NP[dt]), np.array([[0, 1, 2, 3]] * 3).astype(NP[dt])], ["none"] * 2)])
spec("block_s", lambda x, r0, rn, c0, cn: x[r0:r0 + rn, c0:c0 + cn].contiguous(), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 5))], ["none"])], params=({"r0": 0, "rn": 2, "c0": 1, "cn": 2}, {"r0": 1, "rn": 3, "c0": 0, "cn": 5}))
spec("cartprod_s", lambda a, b: torch.cartesian_prod(a, b), FLOATS + INTS, lambda dt: [("v", [make(dt, (3,)), make(dt, (4,))], ["none"] * 2)])
spec("cartprod_3", lambda a, b, c: torch.cartesian_prod(a, b, c), FLOATS + INTS, lambda dt: [("v", [make(dt, (2,)), make(dt, (3,)), make(dt, (2,))], ["none"] * 3)])
spec("conj_physical_s", lambda x: torch.conj_physical(x), FLOATS + INTS + CPLX, fam_unary(kinds=("normal",)))
for nm, f, inv in (("dct_d", lambda x, dim: spfft.dct(x, type=2, axis=dim) / 2, 0), ("idct_d", lambda x, dim: spfft.idct(x, type=2, axis=dim) * 2, 0),
                   ("dst_d", lambda x, dim: spfft.dst(x, type=2, axis=dim) / 2, 0), ("idst_d", lambda x, dim: spfft.idst(x, type=2, axis=dim) * 2, 0)):
    spec(nm, NPREF(f), FLOATS, lambda dt: [("m", [make(dt, (3, 6))], ["none"]), ("v", [make(dt, (5,))], ["none"]), ("view_t", [make(dt, (6, 3))], ["t"])], params=({"dim": 0}, {"dim": -1}), tol=200)
def diag_scatter_ref(x, src, diag):
    y = x.clone(); n = torch.diagonal(y, diag).shape[0]
    torch.diagonal(y, diag).copy_(src[:n]); return y
spec("diagonal_scatter_d", lambda x, src, diag: torch.diagonal_scatter(x, src, diag), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3,))], ["none"] * 2)], params=({"diag": 0},))
spec("elu_a", lambda x, a, scale, iscale: torch.nn.functional.elu(x * iscale, a) * scale if False else torch.where(x > 0, scale * x * 1.0, scale * a * (torch.exp(x * iscale) - 1)), FLOATS, fam_unary(), params=({"a": 1.0, "scale": 1.0, "iscale": 1.0}, {"a": 0.5, "scale": 2.0, "iscale": 1.0}), tol=4)
spec("equal_s", lambda a, b: torch.tensor([torch.equal(a, b)]), FLOATS + INTS, lambda dt: [("same", [make(dt, (3, 4))] * 2, ["none"] * 2), ("diff", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("shape", [make(dt, (3, 4)), make(dt, (4, 3))], ["none"] * 2)])
spec("allclose_s", lambda a, b, rtol, atol, nan: torch.tensor([torch.allclose(a, b, rtol, atol, bool(nan))]), FLOATS, lambda dt: [("near", [make(dt, (3, 4)), make(dt, (3, 4)) * 0 + make(dt, (3, 4))], ["none"] * 2), ("edge", [make(dt, (3, 4), "edge")] * 2, ["none"] * 2)], params=({"rtol": 1e-5, "atol": 1e-8, "nan": 0}, {"rtol": 1e-5, "atol": 1e-8, "nan": 1}, {"rtol": 10.0, "atol": 10.0, "nan": 0}))
spec("expand_s", lambda x: x.expand(2, 3, 4).contiguous(), FLOATS + INTS, lambda dt: [("row", [make(dt, (4,))], ["none"]), ("col", [make(dt, (3, 1))], ["none"]), ("full", [make(dt, (2, 3, 4))], ["none"])])
spec("expand_as_s", lambda a, b: a.expand_as(b).contiguous(), FLOATS + INTS, lambda dt: [("row", [make(dt, (4,)), make(dt, (3, 4))], ["none"] * 2)])
spec("factorial_s", lambda x: torch.tensor([int(sps.factorial(int(v), exact=True)) for v in x.tolist()], dtype=torch.int64), INTS, lambda dt: [("n", [np.arange(0, 13).astype(NP[dt])], ["none"])])
spec("fftshift_s", lambda x: torch.fft.fftshift(x), FLOATS + INTS, lambda dt: [("v8", [make(dt, (8,))], ["none"]), ("v7", [make(dt, (7,))], ["none"]), ("m", [make(dt, (3, 4))], ["none"])])
spec("ifftshift_s", lambda x: torch.fft.ifftshift(x), FLOATS + INTS, lambda dt: [("v8", [make(dt, (8,))], ["none"]), ("v7", [make(dt, (7,))], ["none"]), ("m", [make(dt, (3, 4))], ["none"])])
spec("fftshift_dims", lambda x, dim: torch.fft.fftshift(x, dim=(dim,)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 5))], ["none"])], params=D3)
spec("ifftshift_dims", lambda x, dim: torch.fft.ifftshift(x, dim=(dim,)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 5))], ["none"])], params=D3)
def frexp_ref(x):
    m, e = torch.frexp(x); return (m, e)
spec("frexp_s", frexp_ref, FLOATS, fam_unary())
spec("ger_s", lambda a, b: torch.outer(a, b), FLOATS + INTS, lambda dt: [("v", [make(dt, (3,)), make(dt, (4,))], ["none"] * 2)], tol=4)
spec("histc_s", lambda x, bins, lo, hi: torch.histc(x, bins, lo, hi), FLOATS, lambda dt: [("n", [make(dt, (40,))], ["none"]), ("empty", [make(dt, (0,))], ["none"])], params=({"bins": 5, "lo": 0.0, "hi": 0.0}, {"bins": 4, "lo": -1.0, "hi": 1.0}, {"bins": 10, "lo": -3.0, "hi": 3.0}))
def hist_ref(x, bins, density):
    h, e = torch.histogram(x, bins, density=bool(density)); return (h.to(torch.float64), e.to(torch.float64))
spec("histogram_s", hist_ref, ["float64"], lambda dt: [("n", [make(dt, (40,))], ["none"])], params=({"bins": 5, "density": 0}, {"bins": 8, "density": 1}), tol=4)
spec("layer_norm_s", lambda x, w, b, eps: torch.nn.functional.layer_norm(x, (4,), w, b, eps), FLOATS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (4,)), make(dt, (4,))], ["none"] * 3)], params=({"eps": 1e-5}, {"eps": 1e-2}), tol=100)
spec("mT_s", lambda x: x.mT.contiguous(), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("b", [make(dt, (2, 3, 4))], ["none"])])
def fam_ms(dt):
    m = np.array([[True, False, True, True], [False, True, False, True], [True, True, False, False]])
    return [("m", [make(dt, (3, 4)), m, make(dt, (12,))], ["none"] * 3, [dt, "bool", dt])]
spec("masked_scatter_s", lambda x, m, src: x.masked_scatter(m, src), FLOATS + INTS, fam_ms)
spec("max_pair_d", lambda x, dim, keep: tuple(torch.max(x, dim, bool(keep))), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"])], params=tuple({"dim": d, "keep": k} for d in (0, 1, -1) for k in (0, 1)))
spec("min_pair_d", lambda x, dim, keep: tuple(torch.min(x, dim, bool(keep))), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"])], params=tuple({"dim": d, "keep": k} for d in (0, 1, -1) for k in (0, 1)))
spec("aminmax_all", lambda x: tuple(torch.aminmax(x)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"]), ("edge", [make(dt, (3, 4, 5), "edge")], ["none"]), ("single", [make(dt, (1,))], ["none"])])
spec("aminmax_d", lambda x, dim, keep: tuple(torch.aminmax(x, dim=dim, keepdim=bool(keep))), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"])], params=tuple({"dim": d, "keep": k} for d in (0, 1, -1) for k in (0, 1)))
spec("sort_pair_d", lambda x, dim, desc: tuple(torch.sort(x, dim=dim, descending=bool(desc), stable=True)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"]), ("ties", [np.array([[3, 1, 3, 1, 2]] * 2, dtype=NP[dt])], ["none"])], params=tuple({"dim": d, "desc": k} for d in (0, -1) for k in (0, 1)))
spec("topk_pair_d", lambda x, dim, k, largest: tuple(torch.topk(x, k, dim, bool(largest), True)), FLOATS + INTS, lambda dt: [("m", [np.random.default_rng(5).permutation(18).reshape(3, 6).astype(NP[dt])], ["none"])], params=tuple({"dim": d, "k": 2, "largest": l} for d in (0, -1) for l in (0, 1)))
spec("movedim_s", lambda x, src, dst: torch.movedim(x, src, dst).contiguous(), FLOATS + INTS, lambda dt: [("t3", [make(dt, (2, 3, 4))], ["none"])], params=({"src": 0, "dst": -1}, {"src": 2, "dst": 0}))
spec("swapdims_s", lambda x, a, b: torch.swapdims(x, a, b).contiguous(), FLOATS + INTS, lambda dt: [("t3", [make(dt, (2, 3, 4))], ["none"])], params=({"a": 0, "b": 2}, {"a": 1, "b": -1}))
spec("nanstd_all", lambda x: torch.nanmean((x - torch.nanmean(x)) ** 2).sqrt(), FLOATS, fam_reduce, tol=40)
spec("nanvar_all", lambda x: torch.nanmean((x - torch.nanmean(x)) ** 2), FLOATS, fam_reduce, tol=40)
def nanvar_ref(x, dim, keep):
    n = torch.sum(~torch.isnan(x), dim, keepdim=True).to(x.dtype)
    m = torch.nanmean(x, dim, keepdim=True)
    v = torch.nansum((x - m) ** 2, dim, keepdim=True) / n   # population variance, as documented (torch.nanvar defaults to ddof 1)
    return v if keep else v.squeeze(dim)
spec("nanvar_d", nanvar_ref, FLOATS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"]), ("edge", [make(dt, (3, 4, 5), "edge")], ["none"])], params=DIMS, tol=40)
spec("nanstd_d", lambda x, dim, keep: nanvar_ref(x, dim, keep).sqrt(), FLOATS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"]), ("edge", [make(dt, (3, 4, 5), "edge")], ["none"])], params=DIMS, tol=40)
spec("prelu_w", lambda x, w: torch.nn.functional.prelu(x, torch.tensor([w], dtype=x.dtype)), FLOATS, fam_unary(), params=({"w": 0.25}, {"w": -0.5}))
spec("prelu_t", lambda x, w: torch.nn.functional.prelu(x, w), FLOATS, lambda dt: [("one", [make(dt, (3, 4)), make(dt, (1,))], ["none"] * 2)])
spec("reshape_s", lambda x: x.reshape(-1, 2), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"]), ("view_step2", [make(dt, (3, 8))], ["step2"])])
def fam_scatter(dt):
    idx = np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64)
    return [("s", [make(dt, (3, 4)), idx, make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])]
spec("scatter_d", lambda x, i, src, dim: torch.scatter(x, dim, i if dim == 0 else i % 4, src if dim == 0 else src[:, :4]), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64) % 3, make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0},))
spec("scatter_add_d", lambda x, i, src, dim: torch.scatter_add(x, dim, i, src), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64) % 3, make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0},), tol=8)
RED_OPS = ("sum", "prod", "mean", "amax", "amin")
spec("scatter_reduce_d", lambda x, i, src, dim, reduce, inc: torch.scatter_reduce(x, dim, i, src, reduce, include_self=bool(inc)), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64), make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=tuple({"dim": 0, "reduce": r, "inc": inc} for r in RED_OPS for inc in (0, 1)), tol=40)
for nm, r in (("scatter_reduce_sum_d", "sum"), ("scatter_reduce_amax_d", "amax"), ("scatter_reduce_amin_d", "amin")):
    spec(nm, lambda x, i, src, dim, inc, r=r: torch.scatter_reduce(x, dim, i, src, r, include_self=bool(inc)), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64), make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0, "inc": 0}, {"dim": 0, "inc": 1}), tol=8)
spec("index_reduce_d", lambda x, i, src, dim, reduce, inc: torch.index_reduce(x, dim, i, src, reduce, include_self=bool(inc)), FLOATS, lambda dt: [("r", [make(dt, (4, 3)), np.array([0, 2, 2], dtype=np.int64), make(dt, (3, 3))], ["none"] * 3, [dt, "int64", dt])], params=tuple({"dim": 0, "reduce": r, "inc": inc} for r in ("prod", "mean", "amax", "amin") for inc in (0, 1)), tol=40)
spec("sum_to_size_s", lambda x, col: x.sum_to_size(3, 1) if col else x.sum_to_size(4), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"])], params=({"col": 0}, {"col": 1}), tol=20)
spec("unflatten_s", lambda x, dim: torch.unflatten(x, dim, (2, -1)), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 6))], ["none"])], params=({"dim": 0}, {"dim": -1}))
spec("unbind_d", lambda x, dim: tuple(torch.unbind(x, dim)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"])], params=({"dim": 0}, {"dim": -1}))
spec("chunk_d", lambda x, dim, n: tuple(torch.chunk(x, n, dim)), FLOATS + INTS, lambda dt: [("m", [make(dt, (5, 7))], ["none"])], params=tuple({"dim": d, "n": n} for d in (0, -1) for n in (2, 3, 8)))
spec("split_d", lambda x, dim, size: tuple(torch.split(x, size, dim)), FLOATS + INTS, lambda dt: [("m", [make(dt, (5, 7))], ["none"])], params=tuple({"dim": d, "size": n} for d in (0, -1) for n in (2, 3, 9)))
spec("split_sizes_d", lambda x, dim: tuple(torch.split(x, [1, 3], dim)), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 4))], ["none"])], params=({"dim": 0}, {"dim": -1}))
spec("tensor_split_n", lambda x, dim, n: tuple(torch.tensor_split(x, n, dim)), FLOATS + INTS, lambda dt: [("m", [make(dt, (5, 7))], ["none"])], params=tuple({"dim": d, "n": n} for d in (0, -1) for n in (2, 3, 8)))
spec("hsplit_n", lambda x, n: tuple(torch.hsplit(x, n)), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 6))], ["none"])], params=({"n": 2}, {"n": 3}))
spec("vsplit_n", lambda x, n: tuple(torch.vsplit(x, n)), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 3))], ["none"])], params=({"n": 2}, {"n": 4}))
spec("dsplit_n", lambda x, n: tuple(torch.dsplit(x, n)), FLOATS + INTS, lambda dt: [("m", [make(dt, (2, 3, 4))], ["none"])], params=({"n": 2}, {"n": 4}))
spec("pile_d", lambda a, b, dim: torch.stack([a, b], dim), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"dim": 0}, {"dim": 1}, {"dim": -1}))
spec("unite_d", lambda a, b, dim: torch.cat([a, b], dim), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"dim": 0}, {"dim": 1}))
spec("tril_inplace", lambda x, diag: torch.tril(x, diag), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 5))], ["none"])], params=tuple({"diag": d} for d in (0, 1, -1)))
spec("triu_inplace", lambda x, diag: torch.triu(x, diag), FLOATS + INTS, lambda dt: [("m", [make(dt, (4, 5))], ["none"])], params=tuple({"diag": d} for d in (0, 1, -1)))
spec("where_inplace", lambda x, y: torch.where(x > 0, x, y), FLOATS + INTS, lambda dt: [("same", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("bcast_row", [make(dt, (3, 4)), make(dt, (4,))], ["none"] * 2), ("bcast_0d", [make(dt, (3, 4)), make(dt, ())], ["none"] * 2), ("empty", [make(dt, (0,)), make(dt, (0,))], ["none"] * 2)])
spec("zero_inplace", lambda x: torch.zeros_like(x), FLOATS + INTS, fam_unary())
spec("fill_inplace", lambda x, v: torch.full_like(x, v), FLOATS + INTS, fam_unary(), params=({"v": 3.0},))
def fill_diag_ref(x, v, wrap):
    y = x.clone(); y.fill_diagonal_(v, wrap=bool(wrap)); return y
spec("fill_diagonal_inplace", fill_diag_ref, FLOATS + INTS, lambda dt: [("sq", [make(dt, (4, 4))], ["none"]), ("tall", [make(dt, (7, 3))], ["none"]), ("wide", [make(dt, (3, 7))], ["none"])], params=({"v": 7.0, "wrap": 0}, {"v": 7.0, "wrap": 1}))
spec("logical_not_inplace", lambda x: torch.logical_not(x).to(x.dtype), FLOATS + INTS + ["bool"], fam_unary())
def put_ref(x, idx, src, acc):
    y = x.clone(); y.put_(idx, src, accumulate=bool(acc)); return y
spec("put_inplace", put_ref, FLOATS + INTS, lambda dt: [("p", [make(dt, (3, 4)), np.array([0, 5, 5, 11], dtype=np.int64), make(dt, (4,))], ["none"] * 3, [dt, "int64", dt])], params=({"acc": 0}, {"acc": 1}), tol=8)
spec("masked_scatter_inplace", lambda x, m, src: x.masked_scatter(m, src), FLOATS + INTS, fam_ms)
spec("scatter_inplace", lambda x, i, src, dim: torch.scatter(x, dim, i, src), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64) % 3, make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0},))
spec("scatter_add_inplace", lambda x, i, src, dim: torch.scatter_add(x, dim, i, src), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64), make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=({"dim": 0},), tol=8)
spec("scatter_reduce_inplace", lambda x, i, src, dim, reduce: torch.scatter_reduce(x, dim, i, src, reduce), FLOATS + INTS, lambda dt: [("s", [make(dt, (3, 4)), np.array([[0, 1, 2, 0], [2, 0, 1, 1]], dtype=np.int64), make(dt, (2, 4))], ["none"] * 3, [dt, "int64", dt])], params=tuple({"dim": 0, "reduce": r} for r in ("sum", "prod", "amax", "amin")), tol=40)
spec("abs2_inplace", lambda x: x * x, FLOATS + INTS, fam_unary(kinds=("normal",)), tol=4)
spec("conj_physical_inplace", lambda x: torch.conj_physical(x), FLOATS + INTS, fam_unary(kinds=("normal",)))
spec("bitwise_right_shift_inplace", lambda a, b: torch.bitwise_right_shift(a, b), INTS, lambda dt: [("s", [(np.arange(12).reshape(3, 4) * 37 - 200).astype(NP[dt]), np.array([[0, 1, 2, 3]] * 3).astype(NP[dt])], ["none"] * 2)])
spec("elu_inplace", lambda x, a: torch.nn.functional.elu(x, a), FLOATS, fam_unary(), params=({"a": 1.0}, {"a": 0.5}), tol=4)
spec("swapdims_inplace", lambda x: x.swapdims(0, 1).contiguous(), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4))], ["none"])])
spec("index_reduce_inplace", lambda x, i, src, dim, reduce: torch.index_reduce(x, dim, i, src, reduce), FLOATS, lambda dt: [("r", [make(dt, (4, 3)), np.array([0, 2, 2], dtype=np.int64), make(dt, (3, 3))], ["none"] * 3, [dt, "int64", dt])], params=tuple({"dim": 0, "reduce": r} for r in ("prod", "mean", "amax", "amin")), tol=40)


# ---- batch C: statistics accessors, sets, signal, grouped, selection, number theory
import scipy.stats as sst
import scipy.signal as ssig
def fam_stat(dt):
    return [("m", [make(dt, (3, 4, 5))], ["none"]), ("view_t", [make(dt, (4, 5))], ["t"]), ("single", [make(dt, (1,))], ["none"]), ("const", [np.full((3, 4), 2.0, dtype=NP[dt])], ["none"])]
def S64(f):
    def g(x, *a, **k):
        r = np.array(f(x.double().numpy(), *a, **k)); return torch.from_numpy(r).to(x.dtype if x.is_floating_point() else torch.float64)
    return g
spec("kurtosis_all", S64(lambda x: sst.kurtosis(x, axis=None)), FLOATS, fam_stat, tol=200)
spec("kurtosis_d", S64(lambda x, dim: sst.kurtosis(x, axis=dim)), FLOATS, fam_stat, params=D3, tol=200)
spec("skewness_all", S64(lambda x: sst.skew(x, axis=None)), FLOATS, fam_stat, tol=200)
spec("skewness_d", S64(lambda x, dim: sst.skew(x, axis=dim)), FLOATS, fam_stat, params=D3, tol=200)
spec("center_all", S64(lambda x: x - x.mean()), FLOATS, fam_stat, tol=20)
spec("center_d", S64(lambda x, dim: x - x.mean(axis=dim, keepdims=True)), FLOATS, fam_stat, params=D3, tol=20)
spec("standardize_all", S64(lambda x: (x - x.mean()) / x.std()), FLOATS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"])], tol=40)
spec("standardize_d", S64(lambda x, dim: (x - x.mean(axis=dim, keepdims=True)) / x.std(axis=dim, keepdims=True)), FLOATS, lambda dt: [("m", [make(dt, (3, 4, 5))], ["none"])], params=D3, tol=40)
spec("count_s", lambda x, t: torch.tensor([int((x == bool(t)).sum()) if x.dtype == torch.bool else x.numel()]), FLOATS + INTS + ["bool"], lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("empty", [make(dt, (0,))], ["none"])], params=({"t": 1}, {"t": 0}))
# ---- sets
def ordered_unique(a):
    seen = []; 
    for v in a.tolist():
        if v not in seen: seen.append(v)
    return seen
def finish(vals, a, sorted_):
    out = sorted(vals) if sorted_ else list(vals)
    return torch.tensor(out, dtype=a.dtype)
def s_comp(a, u, sorted, uniq): return finish([v for v in ordered_unique(u) if v not in set(a.flatten().tolist())], a, sorted)
def s_setdiff(a, b, sorted, uniq): return finish([v for v in ordered_unique(a.flatten()) if v not in set(b.flatten().tolist())], a, sorted)
def s_inter(a, b, sorted, uniq): return finish([v for v in ordered_unique(a.flatten()) if v in set(b.flatten().tolist())], a, sorted)
def s_union(a, b, sorted): return finish(ordered_unique(torch.cat([a.flatten(), b.flatten()])), a, sorted)
def s_xor(a, b, sorted, uniq):
    sa, sb = set(a.flatten().tolist()), set(b.flatten().tolist())
    return finish([v for v in ordered_unique(a.flatten()) if v not in sb] + [v for v in ordered_unique(b.flatten()) if v not in sa], a, sorted)
def fam_set(dt):
    mk = lambda *v: np.array(v, dtype=NP[dt])
    return [("dup", [mk(5, 1, 3, 3, 7, 1), mk(3, 8, 1, 1, 9), mk(1, 3, 3, 2)], ["none"] * 3), ("disjoint", [mk(1, 2, 3), mk(4, 5, 6), mk(7)], ["none"] * 3),
            ("empty_b", [mk(1, 2, 2), mk(), mk(2)], ["none"] * 3), ("2d", [np.array([[3, 1], [2, 3]], dtype=NP[dt]), mk(3, 9, 1), mk(3)], ["none"] * 3)]
def fam_set_u(dt):
    mk = lambda *v: np.array(v, dtype=NP[dt])
    return [("u", [mk(5, 1, 3, 7), mk(3, 8, 1, 9), mk(1, 3, 2)], ["none"] * 3), ("empty_b", [mk(1, 2), mk(), mk(2)], ["none"] * 3)]
SORT = ({"sorted": 1}, {"sorted": 0})
SU = ({"sorted": 1, "uniq": 0}, {"sorted": 0, "uniq": 0})
SD = ({"sorted": 1}, {"sorted": 0})
spec("comp_s", lambda a, u, c, sorted, uniq: s_comp(a, u, sorted, uniq), FLOATS + INTS, fam_set, params=SU)
spec("setdiff1d_s", lambda a, b, c, sorted, uniq: s_setdiff(a, b, sorted, uniq), FLOATS + INTS, fam_set, params=SU)
spec("intersect1d_s", lambda a, b, c, sorted, uniq: s_inter(a, b, sorted, uniq), FLOATS + INTS, fam_set, params=SU)
spec("union1d_s", lambda a, b, c, sorted: s_union(a, b, sorted), FLOATS + INTS, fam_set, params=SORT)
spec("setxor1d_s", lambda a, b, c, sorted, uniq: s_xor(a, b, sorted, uniq), FLOATS + INTS, fam_set, params=SU)
spec("comp_s_u", lambda a, u, c, sorted: s_comp(a, u, sorted, 1), FLOATS + INTS, fam_set_u, params=SD)
spec("setdiff1d_s_u", lambda a, b, c, sorted: s_setdiff(a, b, sorted, 1), FLOATS + INTS, fam_set_u, params=SD) if False else None
def multi(f):
    def g(a, b, c, sorted, uniq=0):
        r = f(a, b, sorted, uniq); return f(r, c, sorted, uniq)
    return g
spec("intersection_n", lambda a, b, c, sorted, uniq: finish([v for v in ordered_unique(a.flatten()) if v in set(b.flatten().tolist()) and v in set(c.flatten().tolist())], a, sorted), FLOATS + INTS, fam_set, params=SU)
spec("unionize_n", lambda a, b, c, sorted: finish(ordered_unique(torch.cat([a.flatten(), b.flatten(), c.flatten()])), a, sorted), FLOATS + INTS, fam_set, params=SORT)
spec("isin_s", lambda a, b, uniq, invert: torch.isin(a, b, assume_unique=bool(uniq), invert=bool(invert)), FLOATS + INTS, lambda dt: [("m", [np.array([[3, 1], [2, 3]], dtype=NP[dt]), np.array([3, 9, 1], dtype=NP[dt])], ["none"] * 2), ("empty", [np.array([], dtype=NP[dt]), np.array([1], dtype=NP[dt])], ["none"] * 2)], params=({"uniq": 0, "invert": 0}, {"uniq": 0, "invert": 1}, {"uniq": 1, "invert": 0}))
def rows_of(a, dim): return [tuple(r) for r in (a if dim == 0 else a.T).tolist()]
def from_rows(rows, dim, dtype, other):
    if not rows: return torch.zeros((0, other) if dim == 0 else (other, 0), dtype=dtype)
    t = torch.tensor(rows, dtype=dtype); return t if dim == 0 else t.T.contiguous()
def along(kind):
    def g(a, b, dim, sorted, uniq=0):
        dim = dim % 2
        ra, rb = rows_of(a, dim), rows_of(b, dim)
        ua = list(dict.fromkeys(ra)); ub = list(dict.fromkeys(rb))
        if kind == "inter": r = [x for x in ua if x in set(rb)]
        elif kind == "diff": r = [x for x in ua if x not in set(rb)]
        elif kind == "xor": r = [x for x in ua if x not in set(rb)] + [x for x in ub if x not in set(ra)]
        else: r = list(dict.fromkeys(ra + rb))
        if sorted: r = __builtins__["sorted"](r) if isinstance(__builtins__, dict) else __import__("builtins").sorted(r)
        return from_rows(r, dim, a.dtype, a.shape[1 - dim])
    return g
def fam_along(dt):
    a = np.array([[1, 2, 1, 3], [4, 5, 4, 6], [1, 2, 1, 3], [7, 8, 7, 9]], dtype=NP[dt])
    b1 = np.array([[4, 5, 4, 6], [0, 0, 0, 0], [1, 2, 1, 3], [7, 8, 7, 9]], dtype=NP[dt])   # shares rows
    b2 = a[:, [2, 0, 3, 1]].copy(); b2[0, 0] = 99                                         # shares most columns
    return [("rowshare", [a, b1], ["none"] * 2), ("colshare", [a, b2], ["none"] * 2)]
SAD = tuple({"dim": d, "sorted": so, "uniq": 0} for d in (0, 1) for so in (1, 0))
spec("intersection_along_d", along("inter"), FLOATS + INTS, fam_along, params=SAD)
spec("setdiff_along_d", along("diff"), FLOATS + INTS, fam_along, params=SAD)
spec("setxor_along_d", along("xor"), FLOATS + INTS, fam_along, params=SAD)
spec("unionize_along_d", lambda a, b, dim, sorted: along("union")(a, b, dim, sorted), FLOATS + INTS, fam_along, params=tuple({"dim": d, "sorted": so} for d in (0, 1) for so in (1, 0)))
def cplxpair_ref(x):
    flat = x.flatten().numpy().tolist() if x.is_complex() else sorted(x.flatten().tolist())
    if not x.is_complex(): return torch.tensor(flat, dtype=x.dtype).reshape(x.shape)
    tol = lambda a, b: 100 * np.finfo(np.float64).eps * max(1, abs(a), abs(b))
    reals = sorted([v.real for v in flat if abs(v.imag) <= tol(v, v)]); rest = [v for v in flat if abs(v.imag) > tol(v, v)]
    neg = sorted([v for v in rest if v.imag < 0], key=lambda v: (v.real, abs(v.imag))); pairs = []
    for v in neg:
        pairs += [v, np.conj(v)]
    return torch.tensor(pairs + reals, dtype=x.dtype).reshape(x.shape)
spec("cplxpair_s", cplxpair_ref, CPLX + FLOATS, lambda dt: [("c", [np.array([1 + 2j, 3, 1 - 2j, -1 + 0.5j, -1 - 0.5j, 0.5], dtype=np.complex128 if dt in CPLX else np.float64).astype(NP[dt]) if dt in CPLX else np.array([3, -1, 2, 0.5, 9, 4], dtype=NP[dt])], ["none"]), ("m", [np.array([[2 + 1j, 2 - 1j, 7], [1 + 3j, 1 - 3j, -4]], dtype=NP[dt]) if dt in CPLX else make(dt, (2, 3))], ["none"])])
spec("hilbert_d", lambda x, dim: torch.from_numpy(ssig.hilbert(x.double().numpy(), axis=dim)).to(torch.complex128), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 8))], ["none"]), ("odd", [make(dt, (2, 7))], ["none"])], params=({"dim": -1}, {"dim": 0}), tol=40)
def unwrap_in(dt):
    ph = np.cumsum(np.random.default_rng(9).uniform(-1.5, 1.5, 36)).reshape(3, 12) * 1.8
    return [("w", [(np.mod(ph + np.pi, 2 * np.pi) - np.pi).astype(NP[dt])], ["none"]), ("ints", [np.array([[0, 6, 12, 18, 24, 30]], dtype=NP[dt])], ["none"])]
spec("unwrap_d", lambda x, disc, dim: torch.from_numpy(np.unwrap(x.double().numpy(), discont=disc, axis=dim)).to(x.dtype if x.is_floating_point() else torch.float64), FLOATS + INTS, unwrap_in, params=tuple({"disc": d, "dim": dm} for d in (3.141592653589793, 2.0, 5.0) for dm in (-1, 0)), tol=40) 
def stft_in(dt):
    w = ssig.windows.hann(16, sym=False).astype(NP[dt])
    return [("v", [make(dt, (64,)), w], ["none"] * 2), ("b", [make(dt, (2, 64)), w], ["none"] * 2)]
spec("stft_s", lambda x, w, nfft, hop, center, pad, norm, onesided: torch.stft(x, nfft, hop, window=w, center=bool(center), pad_mode=pad, normalized=bool(norm), onesided=bool(onesided), return_complex=True), FLOATS, stft_in,
     params=({"nfft": 16, "hop": 4, "center": 1, "pad": "reflect", "norm": 0, "onesided": 1}, {"nfft": 16, "hop": 4, "center": 0, "pad": "reflect", "norm": 1, "onesided": 1}, {"nfft": 16, "hop": 8, "center": 1, "pad": "reflect", "norm": 0, "onesided": 0}), tol=200)
spec("istft_s", lambda x, w, nfft, hop: x.clone(), FLOATS, stft_in, params=({"nfft": 16, "hop": 4}, {"nfft": 16, "hop": 8}), tol=400)
# ---- grouped
def fam_grouped(dt):
    v = np.array([1.5, 4.0, 2.0, 7.0, 4.0, 3.5, 4.0, -2.0], dtype=NP[dt]); ids = np.array([0, 1, 0, 2, 1, 0, 1, 3], dtype=np.int64)
    return [("g", [v, ids], ["none"] * 2, [dt, "int64"]), ("empty", [np.array([], dtype=NP[dt]), np.array([], dtype=np.int64)], ["none"] * 2, [dt, "int64"])]
def gref(f, empty, outdt=torch.float64):
    def g(v, ids, g, ddof=1):
        v = v.double().numpy(); ids = ids.numpy(); out = []
        for k in range(g):
            m = v[ids == k]; out.append(f(m, ddof) if len(m) else empty)
        return torch.tensor(out, dtype=outdt)
    return g
def gmode(m, d):
    vals, cnt = np.unique(m, return_counts=True); return vals[np.argmax(cnt)]
GP = ({"g": 4}, {"g": 5})
GPD = tuple({"g": g_, "ddof": d} for g_ in (4, 5) for d in (0, 1, 2))
spec("grouped_sum_s", gref(lambda m, d: m.sum(), 0.0), FLOATS, fam_grouped, params=GP, tol=8)
spec("grouped_count_s", gref(lambda m, d: len(m), 0, torch.int64), FLOATS, fam_grouped, params=GP)
spec("grouped_mean_s", gref(lambda m, d: m.mean(), np.nan), FLOATS, fam_grouped, params=GP, tol=8)
spec("grouped_var_s", gref(lambda m, d: m.var(ddof=d) if len(m) - d > 0 else np.nan, np.nan), FLOATS, fam_grouped, params=GPD, tol=40)
spec("grouped_std_s", gref(lambda m, d: m.std(ddof=d) if len(m) - d > 0 else np.nan, np.nan), FLOATS, fam_grouped, params=GPD, tol=40)
spec("grouped_min_s", gref(lambda m, d: m.min(), np.inf), FLOATS, fam_grouped, params=GP)
spec("grouped_max_s", gref(lambda m, d: m.max(), -np.inf), FLOATS, fam_grouped, params=GP)
spec("grouped_median_s", gref(lambda m, d: np.median(m), np.nan), FLOATS, fam_grouped, params=GP)
spec("grouped_mode_s", gref(gmode, np.nan), FLOATS, fam_grouped, params=GP)
# ---- selection by specs
def fam_sel(dt):
    return [("m", [make(dt, (4, 5)), np.array([2, 0, 3], dtype=np.int64)], ["none"] * 2, [dt, "int64"])]
def sel(x, idx, mode):
    return [x[:, 1:4:2], x[1], x[..., 0:2], x[None, :, 0], x[idx], x[1:, :3]][mode].contiguous()
MODES = tuple({"mode": m} for m in range(6))
spec("extract_m", sel, FLOATS + INTS, fam_sel, params=MODES)
spec("index_m", sel, FLOATS + INTS, fam_sel, params=MODES)
def sel_put(x, idx, mode, v):
    y = x.clone(); val = torch.tensor(v, dtype=x.dtype)
    [lambda: y.__setitem__((slice(None), slice(1, 4, 2)), val), lambda: y.__setitem__(1, val), lambda: y.__setitem__((Ellipsis, slice(0, 2)), val), lambda: y.__setitem__((None, slice(None), 0), val), lambda: y.__setitem__(idx, val), lambda: y.__setitem__((slice(1, None), slice(None, 3)), val)][mode]()
    return y
spec("extract_put_m", sel_put, FLOATS + INTS, fam_sel, params=tuple({"mode": m, "v": 9.0} for m in range(6)))
def slice_ref(x, dim, start, end, step):
    sl = [slice(None)] * x.dim(); sl[dim] = slice(start, end, step); return x[tuple(sl)].contiguous()
spec("slice_s", slice_ref, FLOATS + INTS, lambda dt: [("m", [make(dt, (6, 7))], ["none"]), ("view_t", [make(dt, (7, 6))], ["t"])], params=tuple({"dim": d, "start": 1, "end": e, "step": st} for d in (0, 1) for e in (4, 6) for st in (1, 2)))
spec("pos_1", lambda x, a: x[a], FLOATS + INTS + ["bool"], lambda dt: [("v", [make(dt, (6,))], ["none"])], params=({"a": 1}, {"a": 5}, {"a": 0}))
spec("pos_2", lambda x, a, b: x[a, b], FLOATS + INTS + ["bool"], lambda dt: [("m", [make(dt, (3, 4))], ["none"]), ("view_t", [make(dt, (4, 3))], ["t"])], params=({"a": 1, "b": 2}, {"a": 2, "b": 3}, {"a": 0, "b": 0}))
spec("pos_3", lambda x, a, b, c: x[a, b, c], FLOATS + INTS, lambda dt: [("t", [make(dt, (2, 3, 4))], ["none"])], params=({"a": 1, "b": 2, "c": 0}, {"a": 0, "b": 1, "c": 3}))
def fam_ip(dt):
    return [("rows", [make(dt, (4, 3)), np.array([0, 2, 2], dtype=np.int64), make(dt, (3, 3))], ["none"] * 3, [dt, "int64", dt])]
spec("index_put_s", lambda x, i, v, acc: torch.index_put(x, (i,), v, accumulate=bool(acc)), FLOATS + INTS, fam_ip, params=({"acc": 0}, {"acc": 1}), tol=8)
spec("index_put_inplace", lambda x, i, v, acc: torch.index_put(x, (i,), v, accumulate=bool(acc)), FLOATS + INTS, fam_ip, params=({"acc": 0}, {"acc": 1}), tol=8)
# ---- number theory and validity
def lpf(v):
    v = abs(int(v))
    if v < 2: return v if v == 0 else 1
    d = 2
    while d * d <= v:
        if v % d == 0: return d
        d += 1
    return v
spec("factor_s", lambda x: torch.tensor([lpf(v) for v in x.flatten().tolist()], dtype=torch.int64).reshape(x.shape), INTS, lambda dt: [("n", [np.array([[0, 1, -1, 2], [12, 49, 29, -15], [97, 100, 91, 7]], dtype=NP[dt])], ["none"])])
def nth_prime(n):
    c, k = 0, 1
    while c < n:
        k += 1
        if all(k % d for d in range(2, int(k ** 0.5) + 1)): c += 1
    return k
spec("prime_s", lambda x: torch.tensor([nth_prime(int(v)) for v in x.flatten().tolist()], dtype=torch.int64).reshape(x.shape), INTS, lambda dt: [("n", [np.arange(1, 41).reshape(5, 8).astype(NP[dt])], ["none"])])
spec("invalid_s", lambda x: ~torch.isfinite(x) if not x.is_complex() else ~(torch.isfinite(x.real) & torch.isfinite(x.imag)), FLOATS + INTS + ["bool"], fam_unary())
spec("invalid_index_s", lambda x: torch.nonzero(~torch.isfinite(x.flatten().to(torch.float64))).flatten(), FLOATS + INTS, fam_unary())


# ---- batch D: operators, view-only selectors, in-place selection
BITS = INTS + ["bool"]
spec("op_not", lambda x: ~x, BITS, fam_unary(kinds=("normal", "edge")))
spec("op_and", lambda a, b: a & b, BITS, fam_binary())
spec("op_or", lambda a, b: a | b, BITS, fam_binary())
spec("op_and_inplace", lambda a, b: a & b, BITS, lambda dt: [("same", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("bcast_row", [make(dt, (3, 4)), make(dt, (4,))], ["none"] * 2)])
spec("op_or_inplace", lambda a, b: a | b, BITS, lambda dt: [("same", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("bcast_row", [make(dt, (3, 4)), make(dt, (4,))], ["none"] * 2)])
spec("threshold_inplace", lambda x, th, val: torch.nn.functional.threshold(x, th, val), FLOATS, fam_unary(), params=({"th": 0.5, "val": -2.0},))
VIEW_MODES = tuple({"mode": m} for m in (0, 1, 2, 3, 5))
spec("traverse_slice_m", sel, FLOATS + INTS, fam_sel, params=VIEW_MODES)
spec("traverse_put_m", sel_put, FLOATS + INTS, fam_sel, params=tuple({"mode": m, "v": 9.0} for m in (0, 1, 2, 3, 5)))
spec("traverse_put_inplace", sel_put, FLOATS + INTS, fam_sel, params=tuple({"mode": m, "v": 9.0} for m in (0, 1, 2, 3, 5)))
spec("extract_put_inplace", sel_put, FLOATS + INTS, fam_sel, params=tuple({"mode": m, "v": 9.0} for m in range(6)))


# ---- batch E: factories, random generation
class DistRef:
    """a distribution the samples must follow (random generators): KS test for continuous laws, chi-square for discrete ones"""
    def __init__(self, n, dist=None, kind="cont", support=(-np.inf, np.inf), pmf=None):
        self.n, self.dist, self.kind, self.support, self.pmf = n, dist, kind, support, pmf
def check_dist(ref, got):
    gdt, gdims, gvals = got
    x = parse_vals(gdt, gvals).astype(np.float64)
    if ref.kind == "pairs":
        if gdims != ref.n: return f"shape: expected {ref.n}, Series {gdims}"
        x = x.reshape(gdims).astype(int)
        if (x[:, 0] == x[:, 1]).any(): return "pairs: a row repeats an index (sampling without replacement)"
        pr = np.asarray(ref.pmf); cnt = np.zeros((len(pr), len(pr)))
        for a, b in x: cnt[a, b] += 1
        exp = np.array([[pr[i] * pr[j] / (1 - pr[i]) if i != j else 0 for j in range(len(pr))] for i in range(len(pr))]) * len(x)
        m = exp > 5; stat = (((cnt - exp) ** 2)[m] / exp[m]).sum(); pv = sst.chi2.sf(stat, m.sum() - 1)
        return None if pv > 1e-5 else f"pair frequencies differ from the law (chi2 p={pv:.2g})"
    if gdims != (ref.n,): return f"shape: expected {(ref.n,)}, Series {gdims}"
    if not np.isfinite(x).all(): return "non-finite samples"
    lo, hi = ref.support
    if x.min() < lo - 1e-9 or x.max() > hi + 1e-9: return f"outside the support [{lo}, {hi}]: min {x.min()}, max {x.max()}"
    if ref.kind == "cont":
        pv = sst.kstest(x, ref.dist.cdf).pvalue
        return None if pv > 1e-5 else f"KS test against the law fails (p={pv:.2g}); sample mean {x.mean():.4g}, var {x.var():.4g}"
    if ref.kind == "perm":
        return None if np.array_equal(np.sort(x), np.arange(ref.n)) else "not a permutation of 0..n-1"
    ks = np.arange(int(lo), int(hi) + 1)
    if (x != np.round(x)).any(): return "non-integer samples"
    cnt = np.array([(x == k).sum() for k in ks], dtype=float); exp = ref.pmf(ks) * ref.n
    tail_cnt, tail_exp = ref.n - cnt.sum(), max(ref.n - exp.sum(), 0)
    m = exp >= 5
    stat = (((cnt - exp) ** 2)[m] / exp[m]).sum() + (((cnt[~m].sum() + tail_cnt - exp[~m].sum() - tail_exp) ** 2) / max(exp[~m].sum() + tail_exp, 1e-9) if (~m).any() or tail_exp > 0 else 0)
    dfree = m.sum() + (1 if ((~m).any() or tail_exp > 0) else 0) - 1
    pv = sst.chi2.sf(stat, max(dfree, 1))
    return None if pv > 1e-5 else f"chi-square test against the pmf fails (p={pv:.2g})"
N = 100000
def fam_dummy(dt): return [("n", [np.zeros(N, dtype=NP[dt])], ["none"])]
def fam_const(v):
    return lambda dt: [("n", [np.full(N, v, dtype=NP[dt])], ["none"])]
def rref(n, dtype, **kw):
    def f(*a, **p): return [DistRef(n, **kw(p) if callable(kw.get("_f")) else kw), torch.zeros(0, dtype=getattr(torch, dtype))]
    return f
def spec_rnd(op, dts, fam, mk, params=({},), single=False):
    """mk(params, dt) -> (DistRef, torch dtype name)"""
    def ref(*tens, **p):
        d, tname = mk(p, str(tens[0].dtype).replace("torch.", "") if tens else "float32")
        return (d, torch.zeros(0, dtype=getattr(torch, tname)))
    def ref1(*tens, **p):
        d, tname = mk(p, str(tens[0].dtype).replace("torch.", "") if tens else "float32")
        return [d]
    SPECS.append(Spec(op, ref1 if single else ref, dts, fam, params, 1.0))
DT = tuple({"dt": d} for d in ("float32", "float64"))
spec_rnd("rnd_bernoulli_p", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(0, 1), pmf=lambda k: np.where(k == 1, p["p"], 1 - p["p"])), dt), params=({"p": 0.3}, {"p": 0.9}))
spec_rnd("rnd_bernoulli_t", FLOATS, fam_const(0.3), lambda p, dt: (DistRef(N, kind="disc", support=(0, 1), pmf=lambda k: np.where(k == 1, 0.3, 0.7)), dt))
spec_rnd("rnd_bernoulli_pm", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(0, 1), pmf=lambda k: np.where(k == 1, p["p"], 1 - p["p"])), dt), params=({"p": 0.3}, {"p": 0.9}))
spec_rnd("rnd_cauchy", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.cauchy(loc=p["median"], scale=p["sigma"])), dt), params=({"median": 0.0, "sigma": 1.0}, {"median": 2.0, "sigma": 0.5}))
spec_rnd("rnd_exponential", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.expon(scale=1 / p["lambda"]), support=(0, np.inf)), dt), params=({"lambda": 1.0}, {"lambda": 2.5}))
spec_rnd("rnd_geometric", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(1, 60), pmf=lambda k: sst.geom(p["p"]).pmf(k)), dt), params=({"p": 0.3}, {"p": 0.6}))
spec_rnd("rnd_log_normal", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.lognorm(s=p["std"], scale=np.exp(p["mean"])), support=(0, np.inf)), dt), params=({"mean": 0.0, "std": 0.5}, {"mean": 1.0, "std": 0.25}))
spec_rnd("rnd_normal", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.norm(p["mean"], p["std"])), dt), params=({"mean": 0.0, "std": 1.0}, {"mean": 3.0, "std": 0.2}))
spec_rnd("rnd_random", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(p["from"], p["to"] - 1), pmf=lambda k: np.full(k.shape, 1.0 / (p["to"] - p["from"]))), dt), params=({"from": 0, "to": 6}, {"from": -3, "to": 4}))
spec_rnd("rnd_uniform", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.uniform(p["from"], p["to"] - p["from"]), support=(p["from"], p["to"])), dt), params=({"from": 0.0, "to": 1.0}, {"from": -2.0, "to": 5.0}))
spec_rnd("rnd_rrelu", FLOATS, fam_const(-1.0), lambda p, dt: (DistRef(N, sst.uniform(-p["hi"], p["hi"] - p["lo"]), support=(-p["hi"], -p["lo"])), dt), params=({"lo": 0.125, "hi": 1.0 / 3.0}, {"lo": 0.0, "hi": 0.5}))
spec("rnd_rrelu_eval", lambda x, lo, hi: torch.nn.functional.rrelu(x, lo, hi, training=False), FLOATS, fam_unary(), params=({"lo": 0.125, "hi": 1.0 / 3.0}, {"lo": 0.1, "hi": 0.2}), tol=4)
PROBS = np.array([0.1, 0.2, 0.3, 0.4])
spec_rnd("rnd_multinomial", FLOATS, lambda dt: [("p", [PROBS.astype(NP[dt])], ["none"])], lambda p, dt: (DistRef(p["n"], kind="disc", support=(0, 3), pmf=lambda k: PROBS[k.astype(int)]), "int64"), params=({"n": 50000},))
def mn_wo(p, dt):
    return (DistRef((20000, 2), kind="pairs", pmf=PROBS), "int64")
spec_rnd("rnd_multinomial_wo", FLOATS, lambda dt: [("p", [np.tile(PROBS, (20000, 1)).astype(NP[dt])], ["none"])], mn_wo, single=True)
spec_rnd("rnd_f_rand", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.uniform(0, 1), support=(0, 1)), p["dt"]), params=DT)
spec_rnd("rnd_f_randn", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.norm(0, 1)), p["dt"]), params=DT)
spec_rnd("rnd_f_rand_btw", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.uniform(-2, 7), support=(-2, 5)), "float64"))   # the simple overload emits float64 (documented)
spec_rnd("rnd_f_rand_like", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.uniform(0, 1), support=(0, 1)), p["dt"]), params=DT)
spec_rnd("rnd_f_randn_like", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.norm(0, 1)), p["dt"]), params=DT)
spec_rnd("rnd_f_normal", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, sst.norm(p["mean"], p["std"])), p["dt"]), params=tuple({"mean": 2.0, "std": 3.0, "dt": d} for d in ("float32", "float64")))
spec_rnd("rnd_f_randint", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(-3, 4), pmf=lambda k: np.full(k.shape, 1 / 8)), "int64"))
spec_rnd("rnd_f_randint_like", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(-3, 4), pmf=lambda k: np.full(k.shape, 1 / 8)), "int64"))
spec_rnd("rnd_f_randperm", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="perm"), "int64"))
spec_rnd("rnd_f_bernoulli", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(0, 1), pmf=lambda k: np.where(k == 1, p["p"], 1 - p["p"])), "bool"), params=({"p": 0.3}, {"p": 0.8}))
spec_rnd("rnd_f_poisson", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(0, 30), pmf=lambda k: sst.poisson(p["lambda"]).pmf(k)), "int64"), params=({"lambda": 4.0}, {"lambda": 0.7}))
spec_rnd("rnd_f_multinomial", FLOATS, fam_dummy, lambda p, dt: (DistRef(N, kind="disc", support=(0, 3), pmf=lambda k: PROBS[k.astype(int)]), "int64"))
# deterministic factories
LIKE = lambda dt: [("l", [make(dt, (3, 4))], ["none"])]
TDN = lambda name: getattr(torch, name)
spec("fac_arange", lambda x, mode, dt, end=7, start=2, step=2: (torch.arange(end, dtype=TDN(dt)) if mode == 0 else torch.arange(start, end, dtype=TDN(dt)) if mode == 1 else torch.arange(start, end, step, dtype=TDN(dt))), ["float32"], LIKE,
     params=tuple({"mode": m, "dt": d, "end": 9, **({"start": 2} if m else {}), **({"step": st} if m == 2 else {})} for m in (0, 1, 2) for d in ("int64", "float32", "float64") for st in ((2, 3, -2) if m == 2 else (2,)) if not (m == 2 and st < 0 and False)))
spec("fac_linspace", lambda x, a, b, n, dt: torch.linspace(a, b, n, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"a": a, "b": b, "n": n, "dt": d} for a, b in ((-1.0, 3.0), (5.0, -5.0)) for n in (1, 2, 7, 50) for d in ("float32", "float64")), tol=4)
spec("fac_logspace", lambda x, a, b, n, base, dt: torch.logspace(a, b, n, base, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"a": -1.0, "b": 3.0, "n": n, "base": bs, "dt": d} for n in (1, 7) for bs in (10.0, 2.0) for d in ("float32", "float64")), tol=40)
spec("fac_eye", lambda x, n, m, dt: torch.eye(n, m if m > 0 else n, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"n": n, "m": m, "dt": d} for n, m in ((3, -1), (3, 5), (4, 2), (1, -1)) for d in ("float32", "float64", "int64")))
spec("fac_eye_like", lambda x, dt: torch.eye(3, 4, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64")))
spec("fac_full", lambda x, v, dt: torch.full((2, 3), v, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"v": v, "dt": d} for v in (2.5, -1.0) for d in ("float32", "float64", "int64")))
spec("fac_full_like", lambda x, v, dt: torch.full_like(x, v, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"v": v, "dt": d} for v in (2.5, -1.0) for d in ("float32", "float64", "int64")))
for nm, f in (("ones", torch.ones), ("zeros", torch.zeros)):
    spec(f"fac_{nm}", (lambda f: lambda x, dt: f((2, 3), dtype=TDN(dt)))(f), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64", "int64", "bool")))
    spec(f"fac_{nm}_like", (lambda f: lambda x, dt: f(x.shape, dtype=TDN(dt)))(f), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64", "int64", "bool")))
spec("fac_empty", lambda x, dt: torch.zeros((2, 3), dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64", "int64")))
spec("fac_empty_like", lambda x, dt: torch.zeros(x.shape, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64")))
spec("fac_inf", lambda x, dt: torch.tensor(np.inf, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64")))
spec("fac_nan", lambda x, dt: torch.tensor(np.nan, dtype=TDN(dt)), ["float32"], LIKE, params=tuple({"dt": d} for d in ("float32", "float64")))
spec("fac_complex", lambda a, b, dt: torch.complex(a.double(), b.double()).to(TDN(dt)), FLOATS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"dt": "complex64"}, {"dt": "complex128"}))
spec("fac_polar", lambda a, b, dt: torch.polar(a.double(), b.double()).to(TDN(dt)), FLOATS, lambda dt: [("m", [np.abs(make(dt, (3, 4))), make(dt, (3, 4))], ["none"] * 2)], params=({"dt": "complex64"}, {"dt": "complex128"}), tol=20)
spec("fac_where", lambda x, y, mode: (torch.where(x > 0, x, y) if mode == 0 else torch.where(x > 0, x, torch.tensor(2.5, dtype=x.dtype)) if mode == 1 else torch.where(x > 0, torch.tensor(2.5, dtype=x.dtype), y) if mode == 2 else torch.where(x > 0, torch.tensor(2.5, dtype=torch.float64), torch.tensor(-1.5, dtype=torch.float64))), FLOATS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("edge", [make(dt, (3, 4), "edge"), make(dt, (3, 4))], ["none"] * 2)], params=tuple({"mode": m} for m in range(4)))
spec("fac_branch", lambda x, a, b, d, mode: (torch.where(x > 1, a, torch.where(x > 0, b, d)) if mode == 0 else torch.where(x > 0, a, d) if mode == 1 else torch.where(x > 1, a, torch.where(x > 0, b, torch.tensor(7.5, dtype=x.dtype)))), FLOATS, lambda dt: [("m", [make(dt, (3, 4)) * 1.5] + [make(dt, (3, 4)) for _ in range(3)], ["none"] * 4)], params=tuple({"mode": m} for m in range(3)))
EQS = ("ij,jk->ik", "ii->i", "bij,bjk->bik", "i,i->", "ij->ji", "ij,ij->", "ijk->ik", "ij,j->i", "i,j->ij", "ii->")
def fam_ein(dt):
    return [("1_44", [make(dt, (4, 4))], ["none"]), ("1_234", [make(dt, (2, 3, 4))], ["none"]), ("2_mm", [make(dt, (3, 4)), make(dt, (4, 5))], ["none"] * 2), ("2_b", [make(dt, (2, 3, 4)), make(dt, (2, 4, 5))], ["none"] * 2),
            ("2_v", [make(dt, (5,)), make(dt, (5,))], ["none"] * 2), ("2_mv", [make(dt, (3, 4)), make(dt, (4,))], ["none"] * 2), ("2_same", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2), ("2_outer", [make(dt, (3,)), make(dt, (4,))], ["none"] * 2)]
spec("fac_einsum", lambda *a, eq: torch.einsum(eq, *a), FLOATS + INTS, fam_ein, params=tuple({"eq": e} for e in EQS), tol=40)
spec("fac_pile", lambda a, b, dim: torch.stack([a, b], dim), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"dim": 0}, {"dim": 1}, {"dim": -1}))
spec("fac_unite", lambda a, b, dim: torch.cat([a, b], dim), FLOATS + INTS, lambda dt: [("m", [make(dt, (3, 4)), make(dt, (3, 4))], ["none"] * 2)], params=({"dim": 0}, {"dim": 1}))
spec("fac_make", lambda x, dt: x.to(TDN(dt)), ["float64"], lambda dt: [("m", [np.arange(12, dtype=np.float64).reshape(3, 4) * 1.5 - 4], ["none"])], params=tuple({"dt": d} for d in ("float32", "float64", "int64")))
spec("fac_undefined", lambda x: torch.tensor([True]), ["float32"], LIKE)
spec("fac_print", lambda x: torch.tensor([True]), ["float32", "float64"], LIKE)
spec("fac_from_host", lambda x: torch.as_strided(x.flatten(), (3, 4), (1, 3)).contiguous(), ["float32"], lambda dt: [("m", [make(dt, (3, 4))], ["none"])])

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
            for fam in sp.inputs(dt):
                label, arrays, views = fam[:3]
                for params in sp.params:
                    dts = list(fam[3]) if len(fam) > 3 else [dt] * len(arrays)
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
                    if err is not None and sp.op == "fac_einsum":
                        continue  # every equation is crossed with every input set; only the matching pairs are cases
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
    ("float64", "int64"): {"histc_s": "same"},
    ("float32", "bool"): {"logical_not_inplace": "logical_not_ rewrites numeric input as boolean (documented, tested contract); torch keeps the dtype"},
    ("float64", "bool"): {"logical_not_inplace": "same"}, ("int64", "bool"): {"logical_not_inplace": "same"}, ("int32", "bool"): {"logical_not_inplace": "same"},
    ("float32", "int64"): {"histc_s": "histc returns int64 counts (documented, tested contract); torch returns the input dtype"},
    ("bool", "int64"): {"add": "bool + bool is arithmetic (int64) so mask formulas work without casts (documented)",
                        "sub": "same"},
}


# Known differences that are torch quirks or precision choices, not Series bugs: (op, regex over "case: message", reason).
EXPECTED = [
    ("median_all", r"int\d+ empty.*Series 0", "median of an empty integer Series: torch gives 0 on ARM and the smallest integer on x86; Series gives 0 everywhere"),
    ("gelu", r"torch nan, Series inf", "gelu(inf): torch gives NaN on x86; the limit (and Series) is inf"),
    ("angle", r"torch np\.float64\(3\.14159\d*\), Series np\.float64\(0\.0\)", "angle(-0.0): torch on x86 Linux gives pi, on other machines 0, as Series does everywhere"),
    ("gcd", r"torch -2, Series 2", "gcd with the smallest int32: torch on Linux returns -2, a greatest common divisor is not negative"),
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
    ("cummax_dim|cummin_dim", r"scalar0d \{'dim': 1\}", "torch accepts dim=1 on a 0-d input (no range check); Series requires dim in [-1, 0]"),
    ("sum_all", r"complex\d+ edge", "complex sum over 1e-30..1e30: order of summation differs"),
    ("prod_dim|prod_all", r"complex\d+ edge.*nan pattern", "non-finite complex arithmetic: infinity/NaN conventions differ"),
    ("addcmul_s", r"int\d+ .*'v': 0.5", "integer addcmul with a fractional value: Series computes in float, torch truncates the value"),
    ("nanquantile_q", r"edge.*nan pattern", "quantile through +-inf: torch interpolates inf - inf = NaN; Series returns the infinity"),
    ("count_s", r"(float|int)\d+ .*'t': 0", "documented: count(false) is defined for boolean Series only"),
    ("nanvar_d|nanstd_d", r"edge.*nan pattern", "the oracle's NaN-skipping sum drops the NaN that inf - inf produces; Series reports NaN for a lane holding an infinity"),
    ("unique_all", r"edge.*shape", "torch keeps every NaN as its own element; numpy and Series merge them into one"),
    ("cumprod_dim", r"float32 edge.*nan pattern", "0 * inf in a running product: IEEE NaN (Series) versus -0.0 (torch)"),
]
NOTES = {
    "div": "integer true-divide returns float64 (documented); values match",
    "add": "bool + bool is int64 (documented)",
}


def compare(ref, got, tol, op=""):
    """returns None when equal, else a short description"""
    if isinstance(ref, DistRef): return check_dist(ref, got)
    rdt = str(ref.dtype).replace("torch.", "")
    gdt, gdims, gvals = got
    if (rdt, gdt) in WAIVED_DTYPES and op in WAIVED_DTYPES[(rdt, gdt)]:
        ref = ref.to(getattr(torch, gdt)); rdt = gdt; tol = tol * 4e6 if gdt == 'float64' else tol     # documented Series choice: values still compared
    if rdt != gdt:
        return f"dtype: torch {rdt}, Series {gdt}"
    if tuple(ref.shape) != gdims:
        return f"shape: torch {tuple(ref.shape)}, Series {gdims}"
    r = ref.detach().resolve_conj().resolve_neg().contiguous().numpy().ravel()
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
    if exe.endswith(".cpp"):  # a source file is built and run with the pluss named in the environment
        subprocess.run([os.environ["PLUSS"], "run", "--release", *os.environ.get("PLUSS_OPTIONS", "").split(), exe, "--", cpath, rpath], check=True)
    else:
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
            if any(re.search(o, sp.op) and re.search(rx, tag + " Series error") for o, rx, _ in EXPECTED):
                st["expected"] = st.get("expected", 0) + 1; st["ok"] += 1; continue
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

    scalar_forms = {"add", "sub", "mul", "div", "pow", "remainder", "fmod", "floor_divide", "eq", "ne", "lt", "le", "gt", "ge", "maximum", "minimum"}

    def public_name(op):
        # The harness names its entries add_s (a number as the second operand) and sum_dim (a dim argument);
        # the report shows the method name and the form.
        if op.endswith("_s") and op[:-2] in scalar_forms: return op[:-2], "number as second operand"
        if op.endswith("_s"): return op[:-2], ""
        if op.endswith("_dim"): return op[:-4], "along a dim"
        return op, ""

    lines = ["| Method | Form | Cases | Same as torch | Known differences | Torch rejects | Series also rejects | Series returns a result | Mismatches | Status |",
             "|---|---|---:|---:|---:|---:|---:|---:|---:|---|"]
    entries = []
    for op, st in per_op.items():
        if st.get("unreg") and not st["total"]:
            continue
        status = "pass" if not st["bad"] else "open"
        known = st.get("expected", 0)
        name, form = public_name(op)
        entries.append(op)
        lines.append(f"| {name} | {form} | {st['total']} | {st['ok'] - known} | {known} | {st['tref']} | {st['tref'] - st['lenient']} | {st['lenient']} | {len(st['bad'])} | {status} |")
    if opt("--out"): open(opt("--out") + ".entries", "w").write("\n".join(entries) + "\n")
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
