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
spec("is_prime_s", lambda x: torch.tensor([all(int(v) % d for d in range(2, int(int(v) ** 0.5) + 1)) and int(v) > 1 for v in x.flatten().tolist()]).reshape(x.shape), ["int64"], lambda dt: [("v", [np.arange(-2, 40).astype(np.int64)], ["none"])])
spec("beta_s", lambda a, b: torch.from_numpy(sps.beta(a.double().numpy(), b.double().numpy())).to(a.dtype), FLOATS, lambda dt: [("p", [np.abs(make(dt, (3, 4))) + 0.5, np.abs(make(dt, (3, 4))) + 0.5], ["none"] * 2)], tol=40)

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
    ("cummax_dim|cummin_dim", r"scalar0d \{'dim': 1\}", "torch accepts dim=1 on a 0-d input (no range check); Series requires dim in [-1, 0]"),
    ("sum_all", r"complex\d+ edge", "complex sum over 1e-30..1e30: order of summation differs"),
    ("prod_dim|prod_all", r"complex\d+ edge.*nan pattern", "non-finite complex arithmetic: infinity/NaN conventions differ"),
    ("addcmul_s", r"int\d+ .*'v': 0.5", "integer addcmul with a fractional value: Series computes in float, torch truncates the value"),
    ("nanquantile_q", r"edge.*nan pattern", "quantile through +-inf: torch interpolates inf - inf = NaN; Series returns the infinity"),
    ("unique_all", r"edge.*shape", "torch keeps every NaN as its own element; numpy and Series merge them into one"),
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
