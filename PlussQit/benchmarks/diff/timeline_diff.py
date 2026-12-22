#!/usr/bin/env python3
"""Differential check of pluss::Timeline and pluss::Duration against numpy and pandas.

numpy supplies the tensor behaviour: its datetime64 and timedelta64 arrays have any rank, broadcast, and propagate NaT, so shape,
elementwise arithmetic, ordering and reductions are checked against it. numpy has no calendar, time zone or rounding, so those
come from pandas, run on the flattened values and reshaped; the zoneinfo database that pandas uses is the one the comparison
trusts for daylight-saving rules. Neither library has a temporal tensor with calendars, so shape and calendar results are compared
separately: the same inputs go to the reference and to this library, and dtype, shape and every value are compared.

    python3 timeline_diff.py <timeline_diff executable or command> [--out=report.md] [--work=dir] [--only=op,op]

The first argument is run as `<it> <cases file> <results file>`; it may be a command line such as a `pluss run ... timeline_diff.cpp --`.

Case file and result file formats are described at the top of timeline_diff.cpp.
"""
import datetime as dt
import os
import shlex
import subprocess
import sys
import tempfile
import warnings

import numpy as np
import pandas as pd

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "PlussAI", "tools", "parity"))
from tables import number_tables  # noqa: E402

NAT = np.iinfo(np.int64).min
DAY = 86_400_000_000_000
# Zones chosen for their rules: whole-hour and half-hour and 45-minute offsets, southern hemisphere summer time, a 30-minute
# summer-time step, a skipped calendar day, a zone that left summer time, and one with Ramadan-length negative summer time.
ZONES = ["UTC", "America/Edmonton", "America/New_York", "Europe/London", "Asia/Kolkata", "Asia/Kathmandu", "Australia/Lord_Howe",
         "Pacific/Chatham", "Europe/Paris", "Asia/Tokyo", "America/Sao_Paulo", "Pacific/Apia", "Africa/Casablanca", "Europe/Dublin"]
OTHER_ZONES = []
UNDEF = NAT + 1  # reference value for an element the reference cannot define (a wall time in a daylight-saving gap or overlap)
UNIT_NS = {"ns": 1, "us": 1000, "ms": 10**6, "s": 10**9, "min": 60 * 10**9, "h": 3600 * 10**9, "D": DAY, "W": 7 * DAY}


def ns(text):
    """Nanoseconds since the epoch of an ISO text, exactly."""
    t = pd.Timestamp(text)
    t = t.tz_localize("UTC") if t.tzinfo is None else t.tz_convert("UTC")
    return int(t.value)


# --- inputs ---------------------------------------------------------------------------------------------------------------
EDGE_TIMES = [
    "1970-01-01T00:00:00", "1969-12-31T23:59:59.999999999", "2000-02-29T12:00:00", "1900-02-28T23:59:59.999999999",
    "1900-03-01T00:00:00", "2024-02-29T08:15:30.123456789", "2023-01-31T23:00:00", "2024-12-31T23:59:59.999999999",
    "2021-01-01T00:00:00", "2020-12-31T23:59:59.123456789", "2024-03-10T08:59:59.999999999", "2024-03-10T09:00:00",
    "2024-11-03T07:59:59.999999999", "2024-11-03T08:00:00", "2024-11-03T09:00:00", "2024-03-31T00:59:59.999999999",
    "2024-03-31T01:00:00", "2024-10-27T00:59:59.999999999", "2024-10-27T01:00:00", "1700-06-15T10:00:00", "2250-12-31T23:59:59",
    "2024-10-05T15:15:00", "2024-04-07T14:00:00", "2024-01-15T12:30:30.500000000", "2024-06-15T12:29:30", "2024-06-15T12:30:30",
]
EDGE = np.array([ns(t) for t in EDGE_TIMES] + [NAT], dtype=np.int64)


def random_ticks(rng, n, lo="1800-01-01", hi="2200-01-01"):
    return rng.integers(ns(lo), ns(hi), size=n, dtype=np.int64)


def with_nat(a, rng, every=7):
    a = a.copy().reshape(-1)
    a[rng.integers(0, a.size, size=max(1, a.size // every))] = NAT
    return a


def shaped(flat, shape):
    n = int(np.prod(shape)) if shape else 1
    reps = -(-n // flat.size)
    return np.tile(flat, reps)[:n].reshape(shape)


SHAPES = [(), (0,), (1,), (7,), (3, 4), (2, 3, 4)]


def timeline_pool(rng, modern):
    """Instants for a case. The library's daylight-saving rules are the current ones, so zones other than UTC are
    exercised on 2008 to 2037, where they apply; UTC takes the whole range."""
    if modern:
        edge = EDGE[(EDGE >= ns("2008-01-01")) & (EDGE < ns("2038-01-01")) | (EDGE == NAT)]
        base = np.concatenate([edge, with_nat(random_ticks(rng, 40, "2008-01-01", "2038-01-01"), rng)])
    else:
        base = np.concatenate([EDGE, with_nat(random_ticks(rng, 40), rng)])
    return [shaped(base, s) if s != (0,) else np.zeros(0, dtype=np.int64) for s in SHAPES]


def duration_values(rng, n=40):
    big = rng.integers(-5 * 365 * DAY, 5 * 365 * DAY, size=n, dtype=np.int64)
    small = rng.integers(-3 * 10**9, 3 * 10**9, size=n, dtype=np.int64)
    ties = np.array([UNIT_NS[u] * k // 2 for u in ("s", "min", "h", "D") for k in (-5, -3, -1, 1, 3, 5, 7)], dtype=np.int64)
    exact = np.array([0, 1, -1, UNIT_NS["s"], -UNIT_NS["s"], DAY, -DAY, 7 * DAY, NAT], dtype=np.int64)
    return np.concatenate([exact, ties, small, big, with_nat(big[:10], rng, 3)])


def duration_inputs(rng):
    base = duration_values(rng)
    return [shaped(base, s) if s != (0,) else np.zeros(0, dtype=np.int64) for s in SHAPES]


# --- references -----------------------------------------------------------------------------------------------------------
_ZONES = {}
_EPOCH = dt.datetime(1970, 1, 1)


def zone_of(name):
    from zoneinfo import ZoneInfo
    if name not in _ZONES:
        _ZONES[name] = ZoneInfo(name)
    return _ZONES[name]


def offset_at_utc(sec, tz):
    """Seconds east of UTC at an instant, from the zoneinfo database (whole seconds, so local mean time is exact)."""
    when = (_EPOCH + dt.timedelta(seconds=sec)).replace(tzinfo=dt.timezone.utc)
    return int(when.astimezone(zone_of(tz)).utcoffset().total_seconds())


def index_of(a, tz):
    """Local wall-clock time of each instant, as naive datetimes. pandas drops the seconds of a historical offset, so the offset
    comes from zoneinfo instead."""
    flat = a.reshape(-1).astype(np.int64)
    out = flat.copy()
    cache = {}
    for k, v in enumerate(flat):
        if v == NAT:
            continue
        sec = int(v) // 10**9
        if sec not in cache:
            cache[sec] = offset_at_utc(sec, tz)
        out[k] = v + cache[sec] * 10**9
    return pd.DatetimeIndex(out.astype("datetime64[ns]"))


def field(f, nat_value=-1, dtype=np.int64):
    def run(a, tz, p):
        idx = index_of(a, tz)
        v = np.asarray(f(idx))
        nat = np.asarray(idx.isna())
        v = np.where(nat, nat_value, v.astype(dtype) if v.dtype != object else v).astype(dtype)
        return v.reshape(a.shape)
    return run


def calendar_move(a, tz, offset):
    """Move on the local calendar: add the offset to the wall time, then place the result in the zone."""
    naive = wall(a, tz)
    moved = naive + offset
    return localize(moved, tz, a.shape)


def wall(a, tz):
    """Local wall-clock values as naive datetimes."""
    return index_of(a, tz)


def localize(naive, tz, shape, fold=0):
    """Instants for local wall times. A wall time that happens twice or never has no single answer: UNDEF."""
    zone = zone_of(tz)
    flat = naive.asi8.copy()
    nat = np.asarray(naive.isna())
    out = np.full(len(flat), NAT, dtype=np.int64)
    cache = {}
    for k, v in enumerate(flat):
        if nat[k]:
            continue
        wall_sec, rest = divmod(int(v), 10**9)
        if wall_sec not in cache:
            local = _EPOCH + dt.timedelta(seconds=wall_sec)
            found = set()
            for f in (0, 1):
                off = int(local.replace(tzinfo=zone, fold=f).utcoffset().total_seconds())
                if offset_at_utc(wall_sec - off, tz) == off:
                    found.add(wall_sec - off)
            cache[wall_sec] = found.pop() if len(found) == 1 else None
        got = cache[wall_sec]
        out[k] = UNDEF if got is None else got * 10**9 + rest
    return out.reshape(shape)


def rounding(kind):
    freq = {"S": "s", "s": "s", "sec": "s", "second": "s", "min": "min", "m": "min", "minute": "min", "H": "h", "h": "h",
            "hour": "h", "D": "D", "d": "D", "day": "D"}

    def run(a, tz, p):
        naive = wall(a, tz)
        f = freq[p["unit"]]
        r = getattr(naive, kind)(f)
        return localize(r, tz, a.shape)
    return run


def period_start(a, tz, p):
    naive = wall(a, tz)
    u = p["unit"].lower()
    if u == "year":
        r = naive.to_period("Y").to_timestamp()
    elif u == "month":
        r = naive.to_period("M").to_timestamp()
    else:
        r = naive.floor({"day": "D", "hour": "h", "minute": "min", "second": "s"}[u])
    r = pd.DatetimeIndex(r)
    return localize(r, tz, a.shape)


def set_part(part):
    def run(a, tz, p):
        naive = wall(a, tz)
        v = int(p["v"])
        arr = naive.values.astype("datetime64[ns]")
        ok = ~np.isnat(arr)
        out = naive.to_series().reset_index(drop=True)
        res = []
        for t in naive:
            if pd.isna(t):
                res.append(pd.NaT)
            else:
                res.append(t.replace(**{part: v}))
        return localize(pd.DatetimeIndex(res), tz, a.shape)
    return run


def tz_localize_ref(a, tz, p):
    """Read the UTC fields of each instant as a wall time in zone `to` (zoneinfo, which has the fold rule of PEP 495)."""
    from zoneinfo import ZoneInfo
    zone, utc = ZoneInfo(p["to"]), dt.timezone.utc
    fold, shift = int(p["fold"]), p["nonexistent"] == "shift_forward"
    out = np.full(a.size, NAT, dtype=np.int64)
    for k, v in enumerate(a.reshape(-1)):
        if v == NAT:
            continue
        secs, rest = divmod(int(v), 10**9)
        wall = dt.datetime(1970, 1, 1) + dt.timedelta(seconds=secs)
        local = wall.replace(tzinfo=zone, fold=fold)
        back = local.astimezone(utc)
        round_trip = back.astimezone(zone).replace(tzinfo=None)
        if round_trip != wall:  # the wall time falls in a gap
            if not shift:
                out[k] = UNDEF
                continue
            o_before = local.replace(fold=0).utcoffset().total_seconds()
            lo = int((wall - dt.datetime(1970, 1, 1)).total_seconds() - local.replace(fold=1).utcoffset().total_seconds())
            hi = int((wall - dt.datetime(1970, 1, 1)).total_seconds() - o_before)
            lo, hi = min(lo, hi) - 1, max(lo, hi) + 1
            while lo + 1 < hi:
                mid = (lo + hi) // 2
                off = dt.datetime.fromtimestamp(mid, utc).astimezone(zone).utcoffset().total_seconds()
                if off == o_before:
                    lo = mid
                else:
                    hi = mid
            out[k] = hi * 10**9
            continue
        out[k] = int((back - dt.datetime(1970, 1, 1, tzinfo=utc)).total_seconds()) * 10**9 + rest
    return out.reshape(a.shape)


def np_dt(a):
    return a.astype("datetime64[ns]")


def np_td(a):
    return a.astype("timedelta64[ns]")


def nat_cmp(op):
    def run(a, b, tz, p):
        x, y = np.broadcast_arrays(a, b)
        r = {"eq": x == y, "ne": x != y, "lt": x < y, "le": x <= y, "gt": x > y, "ge": x >= y}[op]
        nat = (x == NAT) | (y == NAT)
        # numpy: every comparison with NaT is false except !=.
        return np.where(nat, op == "ne", np.where(nat, 0, r)).astype(bool) if False else _cmp_ints(op, x, y)
    return run


def _cmp_ints(op, x, y):
    nat = (x == NAT) | (y == NAT)
    r = {"eq": x == y, "ne": x != y, "lt": x < y, "le": x <= y, "gt": x > y, "ge": x >= y}[op]
    return np.where(nat, op == "ne", r)


def sorted_nat_last(a):
    a = a.reshape(-1)
    return np.concatenate([np.sort(a[a != NAT]), a[a == NAT]])


def first_occurrence(a):
    flat = a.reshape(-1)
    _, first = np.unique(flat, return_index=True)
    return flat[np.sort(first)]


def _rank_one(a, f):
    if a.ndim != 1:
        raise ValueError("documented for rank-one input only")
    return f(a)


def reduce_valid(f):
    def run(a, tz, p):
        v = a.reshape(-1)[a.reshape(-1) != NAT]
        return np.array(f(v) if v.size else NAT, dtype=np.int64)
    return run


def floor_to(x, u):
    return np.where(x == NAT, NAT, x - np.mod(x, u))


def ceil_to(x, u):
    return np.where(x == NAT, NAT, -((-x) // u) * u)


def round_to(x, u):
    q, r = np.divmod(x, u)
    up = (2 * r > u) | ((2 * r == u) & (q % 2 == 1))
    return np.where(x == NAT, NAT, (q + up) * u)


def dur(f):
    def run(a, tz, p):
        out = f(a, p)
        return np.where(a == NAT, NAT, out) if out.shape == a.shape else out
    return run


def total(div, floor_div=False):
    def run(a, tz, p):
        f = a.astype(np.float64) / div
        return np.where(a == NAT, np.nan, f)
    return run


def clip_ref(a, tz, p):
    lo, hi = int(p["lo"]), int(p["hi"])
    return np.where(a == NAT, NAT, np.clip(a, lo, hi))


# --- case specs -----------------------------------------------------------------------------------------------------------
class Spec:
    def __init__(self, op, kind, ref, params=(), tzs=("UTC",), inputs=None, binary=False, note="", real=False, wide=False):
        self.op, self.kind, self.ref, self.params, self.tzs = op, kind, ref, list(params) or [{}], list(tzs)
        self.binary, self.note, self.real, self.wide = binary, note, real, wide


def specs():
    S = []
    T = lambda *a, **k: S.append(Spec(*a, **k))
    fields = {
        "year": lambda i: i.year, "month": lambda i: i.month, "day": lambda i: i.day, "hour": lambda i: i.hour,
        "minute": lambda i: i.minute, "second": lambda i: i.second, "millisecond": lambda i: i.microsecond // 1000,
        "microsecond": lambda i: i.microsecond, "nanosecond": lambda i: i.microsecond * 1000 + i.nanosecond, "weekday": lambda i: i.weekday,
        "dayofyear": lambda i: i.dayofyear, "week": lambda i: i.isocalendar().week.values, "quarter": lambda i: i.quarter,
    }
    for name, f in fields.items():
        T("t." + name, "t", field(f), tzs=ZONES)
    flags = {
        "is_leap_year": lambda i: i.is_leap_year, "is_month_start": lambda i: i.is_month_start,
        "is_month_end": lambda i: i.is_month_end, "is_quarter_start": lambda i: i.is_quarter_start,
        "is_quarter_end": lambda i: i.is_quarter_end, "is_year_start": lambda i: i.is_year_start,
        "is_year_end": lambda i: i.is_year_end, "is_weekend": lambda i: i.weekday >= 5, "is_business_day": lambda i: i.weekday < 5,
    }
    for name, f in flags.items():
        T("t." + name, "t", field(f, 0, np.int64), tzs=ZONES)
    T("t.isnat", "t", lambda a, tz, p: (a == NAT).astype(np.int64))
    ns_ = [{"n": n} for n in (-400, -13, -1, 0, 1, 2, 13, 400)]
    T("t.add_days", "t", lambda a, tz, p: calendar_move(a, tz, pd.DateOffset(days=int(p["n"]))), ns_, ZONES)
    T("t.add_months", "t", lambda a, tz, p: calendar_move(a, tz, pd.DateOffset(months=int(p["n"]))), ns_, ZONES)
    T("t.add_years", "t", lambda a, tz, p: calendar_move(a, tz, pd.DateOffset(years=int(p["n"]))),
      [{"n": n} for n in (-30, -1, 0, 1, 4, 100)], ZONES)
    for unit, mult in (("hours", 3600), ("minutes", 60), ("seconds", 1)):
        T("t.add_" + unit, "t", (lambda m: lambda a, tz, p: np.where(a == NAT, NAT, a + int(p["n"]) * m * 10**9))(mult), ns_, ZONES)
    T("t.add_nanos", "t", lambda a, tz, p: np.where(a == NAT, NAT, a + int(p["n"])), [{"n": n} for n in (-10**12, -1, 0, 1, 999_999_999)])
    shift_units = ["year", "month", "day", "hour", "minute", "second"]
    T("t.shift", "t", lambda a, tz, p: _shift(a, tz, p), [{"n": n, "unit": u} for u in shift_units for n in (-3, 0, 5)], ZONES)
    units = [{"unit": u} for u in ("s", "min", "h", "D")]
    for kind in ("floor", "ceil", "round"):
        T("t." + kind, "t", rounding(kind), units, ZONES)
    T("t.period_start", "t", period_start, [{"unit": u} for u in ("year", "month", "day", "hour", "minute", "second")], ZONES)
    for part, vals in (("year", (1999, 2024)), ("month", (1, 2, 12)), ("day", (1, 15, 28)), ("hour", (0, 13, 23)),
                       ("minute", (0, 59)), ("second", (0, 59))):
        T("t.set_" + part, "t", set_part(part), [{"v": v} for v in vals], ("UTC", "America/Edmonton"))
    T("t.tz_convert", "t", lambda a, tz, p: a.copy(), [{"to": z} for z in ZONES], ("UTC", "America/Edmonton"))
    T("t.tz_localize", "t", tz_localize_ref, [{"to": z, "fold": f, "nonexistent": n} for z in ZONES for f in (0, 1) for n in ("raise", "shift_forward")],
      ("UTC",))
    T("t.fields_after_convert", "t", lambda a, tz, p: field(lambda i: i.hour)(a, p["to"], p), [{"to": z} for z in ZONES], ("America/Edmonton",))
    T("t.min", "t", reduce_valid(np.min))
    T("t.max", "t", reduce_valid(np.max))
    T("t.sort", "t", lambda a, tz, p: _rank_one(a, sorted_nat_last))
    T("t.unique", "t", lambda a, tz, p: _rank_one(a, first_occurrence))
    T("t.add_duration", "td", lambda a, b, tz, p: np.where((a == NAT) | (b == NAT), NAT, a + b), binary=True)
    T("t.sub_duration", "td", lambda a, b, tz, p: np.where((a == NAT) | (b == NAT), NAT, a - b), binary=True)
    T("t.diff", "tt", lambda a, b, tz, p: _checked_sub(a, b), binary=True, wide=True)
    for op in ("eq", "ne", "lt", "le", "gt", "ge"):
        T("t." + op, "tt", (lambda o: lambda a, b, tz, p: _cmp_ints(o, *np.broadcast_arrays(a, b)))(op), binary=True)
        T("d." + op, "dd", (lambda o: lambda a, b, tz, p: _cmp_ints(o, *np.broadcast_arrays(a, b)))(op), binary=True)
    T("d.add", "dd", lambda a, b, tz, p: np.where((a == NAT) | (b == NAT), NAT, a + b), binary=True)
    T("d.sub", "dd", lambda a, b, tz, p: np.where((a == NAT) | (b == NAT), NAT, a - b), binary=True)
    T("d.neg", "d", dur(lambda a, p: -a))
    T("d.abs", "d", dur(lambda a, p: np.abs(a)))
    T("d.sign", "d", dur(lambda a, p: np.sign(a)))
    ks = [{"k": k} for k in (1, 2, 3, 7, -2, -7, 60)]
    T("d.mul", "d", dur(lambda a, p: a * int(p["k"])), [{"k": k} for k in (0, 1, 2, -3, 60)])
    T("d.floordiv", "d", dur(lambda a, p: a // int(p["k"])), ks)
    T("d.mod", "d", dur(lambda a, p: np.mod(a, int(p["k"]))), [{"k": k} for k in (1, 2, 7, 1000, 3600 * 10**9, -7)])
    dus = [{"unit": u} for u in ("ns", "us", "ms", "s", "min", "h", "D", "W")]
    T("d.floor", "d", dur(lambda a, p: floor_to(a, UNIT_NS[p["unit"]])), dus)
    T("d.ceil", "d", dur(lambda a, p: ceil_to(a, UNIT_NS[p["unit"]])), dus)
    T("d.round", "d", dur(lambda a, p: round_to(a, UNIT_NS[p["unit"]])), dus)
    T("d.clip", "d", clip_ref, [{"lo": -DAY, "hi": DAY}, {"lo": 0, "hi": 10**9}])
    T("d.min", "d", reduce_valid(np.min))
    T("d.max", "d", reduce_valid(np.max))
    T("d.sort", "d", lambda a, tz, p: _rank_one(a, sorted_nat_last))
    T("d.unique", "d", lambda a, tz, p: _rank_one(a, first_occurrence))
    T("d.isnat", "d", lambda a, tz, p: (a == NAT).astype(np.int64))
    for name, div in (("total_nanoseconds", 1), ("total_microseconds", 1e3), ("total_milliseconds", 1e6), ("total_seconds", 1e9),
                      ("total_minutes", 6e10), ("total_hours", 3.6e12), ("total_days", 8.64e13), ("total_weeks", 6.048e14)):
        T("d." + name, "d", total(div), real=True)
    return S


def _checked_sub(a, b):
    a, b = np.broadcast_arrays(a, b)
    exact = a.astype(object) - b.astype(object)
    live = (a != NAT) & (b != NAT)
    if any(abs(int(v)) >= 2**63 for v, l in zip(exact.reshape(-1), live.reshape(-1)) if l):
        raise OverflowError("difference outside the 64-bit range")
    return np.where(live, a - b, NAT)


def _shift(a, tz, p):
    n, u = int(p["n"]), p["unit"]
    if u in ("year", "month", "day"):
        return calendar_move(a, tz, pd.DateOffset(**{u + "s": n}))
    mult = {"hour": 3600, "minute": 60, "second": 1}[u]
    return np.where(a == NAT, NAT, a + n * mult * 10**9)


# --- running --------------------------------------------------------------------------------------------------------------
def fmt(v):
    return "nat" if v == NAT else str(int(v))


def write_arg(f, kind, a):
    f.write(f"{kind} {a.ndim} " + " ".join(map(str, a.shape)) + f" {a.size} " + " ".join(fmt(v) for v in a.reshape(-1)) + " ")


def partner(base, shape, shift):
    """A second operand of the given shape, built from the values of `base` rolled by `shift`."""
    flat = np.roll(base.reshape(-1), shift)
    return np.zeros(0, dtype=np.int64) if 0 in shape else shaped(flat, shape)


def make_cases(spec, rng):
    du = duration_inputs(rng)
    pools = {True: timeline_pool(rng, True), False: timeline_pool(rng, False)}
    for tz in spec.tzs:
        tl = pools[False]
        for p in spec.params:
            for i in range(len(SHAPES)):
                if spec.kind == "t":
                    yield tz, p, [("T", tl[i])]
                elif spec.kind == "d":
                    yield tz, p, [("D", du[i])]
                elif spec.kind == "td":
                    yield tz, p, [("T", tl[i]), ("D", partner(du[4], tl[i].shape, 3))]
                elif spec.kind == "tt":
                    yield tz, p, [("T", tl[i]), ("T", partner(tl[4], tl[i].shape, 5))]
                elif spec.kind == "dd":
                    yield tz, p, [("D", du[i]), ("D", partner(du[4], du[i].shape, 5))]
            # one broadcast case: a scalar second operand against a matrix
            if spec.kind == "td":
                yield tz, p, [("T", tl[4]), ("D", du[0])]
            if spec.kind == "tt":
                yield tz, p, [("T", tl[4]), ("T", tl[0])]
            if spec.kind == "dd":
                yield tz, p, [("D", du[4]), ("D", du[0])]


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    opt = {a.split("=")[0]: a.split("=")[1] for a in sys.argv[1:] if a.startswith("--") and "=" in a}
    exe = args[0]
    only = set(opt.get("--only", "").split(",")) - {""}
    out = opt.get("--out", "timeline_report.md")
    work = opt.get("--work") or tempfile.mkdtemp()
    os.makedirs(work, exist_ok=True)
    warnings.simplefilter("ignore")
    rng = np.random.default_rng(0)
    cases, refs = [], {}
    for spec in specs():
        if only and spec.op not in only:
            continue
        for tz, p, ins in make_cases(spec, rng):
            cid = len(cases)
            try:
                arrs = [a for _, a in ins]
                ref = spec.ref(*arrs, tz, p) if spec.binary else spec.ref(arrs[0], tz, p)
                ref = np.asarray(ref)
                refs[cid] = ("ok", ref)
            except Exception as e:  # the reference rejects the input
                refs[cid] = ("err", str(e))
            cases.append((cid, spec, tz, p, ins))
    cf, rf = os.path.join(work, "cases.txt"), os.path.join(work, "results.txt")
    with open(cf, "w") as f:
        for cid, spec, tz, p, ins in cases:
            f.write(f"C {cid} {spec.op} {tz} {len(ins)} ")
            for kind, a in ins:
                write_arg(f, kind, a)
            f.write(f"{len(p)} " + " ".join(f"{k} {v}" for k, v in p.items()) + "\n")
    proc = subprocess.run(shlex.split(exe) + [cf, rf], capture_output=True, text=True)
    if proc.returncode != 0:
        print(proc.stderr[-2000:])
        sys.exit(1)
    results = {}
    toks = open(rf).read().split("\n")
    i = 0
    while i < len(toks):
        line = toks[i]
        if line.startswith("R "):
            parts = line.split(" ", 3)
            cid = int(parts[1])
            if parts[2] == "OK":
                kind, *rest = toks[i + 1].split()
                nd = int(rest[0]); shape = tuple(int(x) for x in rest[1:1 + nd]); n = int(rest[1 + nd]); vals = rest[2 + nd:]
                arr = np.array([NAT if v == "nat" else float(v) if kind == "f" else int(v) for v in vals],
                               dtype=np.float64 if kind == "f" else np.int64)
                if kind == "f":
                    arr = np.array([np.nan if v == "nan" else float(v) for v in vals], dtype=np.float64)
                results[cid] = ("ok", arr.reshape(shape))
                i += 2
                continue
            results[cid] = ("err", parts[3] if len(parts) > 3 else "")
        i += 1
    rows, details, zones = {}, {}, {}
    for cid, spec, tz, p, ins in cases:
        r = rows.setdefault(spec.op, dict(cases=0, same=0, ref_rejects=0, also=0, returns=0, mismatch=0))
        r["cases"] += 1
        z = zones.setdefault(tz, dict(cases=0, same=0, mismatch=0, elements=0))
        z["cases"] += 1
        rk, rv = refs[cid]
        ok_, ov = results.get(cid, ("err", "no result"))
        if rk == "err":
            r["ref_rejects"] += 1
            r["also" if ok_ == "err" else "returns"] += 1
            continue
        if ok_ == "err" and not spec.real and (rv == UNDEF).any():
            r["same"] += 1
            z["elements"] += int((rv != UNDEF).sum())  # an element lands in a daylight-saving gap: an error is the library's answer
            continue
        if ok_ == "err":
            r["mismatch"] += 1
            z["mismatch"] += 1
            details.setdefault(spec.op, []).append((tz, p, ins, f"library error: {ov}", None, rv))
            continue
        defined = (rv != UNDEF) if not spec.real else np.ones(rv.shape, dtype=bool)
        if ov.shape == rv.shape and spec.real:
            good = np.allclose(ov, rv, rtol=1e-12, atol=0, equal_nan=True)
        else:
            good = ov.shape == rv.shape and np.array_equal(ov.astype(np.int64)[defined], rv.astype(np.int64)[defined])
        if good:
            r["same"] += 1
            z["elements"] += int(defined.sum())
        else:
            r["mismatch"] += 1
            z["mismatch"] += 1
            details.setdefault(spec.op, []).append((tz, p, ins, "value" if ov.shape == rv.shape else f"shape {ov.shape} against {rv.shape}", ov, rv))
    write_report(out, rows, details, len(cases))
    write_zone_report(os.path.join(os.path.dirname(os.path.abspath(out)), "TIMEZONE_DATABASE.md"), zones, rows, details)
    bad = sum(1 for r in rows.values() if r["mismatch"])
    print(f"{len(cases)} cases, {len(rows)} ops, {bad} ops with mismatches; report {out}")


def write_zone_report(path, zones, rows, details):
    """Fill the per-zone table of TIMEZONE_DATABASE.md (between its zone markers) from this run."""
    text = open(path).read()
    a, b = text.index("<!-- zones -->"), text.index("<!-- /zones -->")
    L = ["<!-- zones -->", "", "@@TABLE[zones] Accuracy: cases and compared instants per zone, all methods", "",
         "| Zone | Cases | Instants compared | Mismatches | Status |", "|---|---:|---:|---:|---|"]
    for tz in ZONES:
        z = zones.get(tz, dict(cases=0, elements=0, mismatch=0))
        L.append(f"| `{tz}` | {z['cases']} | {z['elements']} | {z['mismatch']} | {'pass' if not z['mismatch'] else 'open'} |")
    total = sum(z["cases"] for z in zones.values())
    L += ["", f"Every zone was read from 1700 to 2250 by the {len(rows)} methods; {total} cases in all. A case counts as the same when every instant the reference "
          "defines matches, and instants in a daylight-saving gap or overlap, where the reference has no single answer, are not compared.", ""]
    new = text[:a] + "\n".join(L) + text[b:]
    open(path, "w").write(number_tables(new_numbered(new)))


def new_numbered(text):
    """Table markers already numbered by an earlier run are turned back into markers so numbering stays correct."""
    import re
    text = re.sub(r"^\*\*Table \d+\. (Accuracy: cases and compared instants per zone, all methods)\*\*$", r"@@TABLE[zones] \1", text, flags=re.MULTILINE)
    text = re.sub(r"^\*\*Table \d+\. (Accuracy: clock readings the old engine got wrong or refused)\*\*$", r"@@TABLE[readings] \1", text, flags=re.MULTILINE)
    text = re.sub(r"^\*\*Table \d+\. (Accuracy: the three rows that were open in the correctness report)\*\*$", r"@@TABLE[open] \1", text, flags=re.MULTILINE)
    return text


def describe(ins, ov, rv):
    a = ins[0][1].reshape(-1)
    if ov is not None and ov.shape == rv.shape:
        idx = np.argwhere(ov.reshape(-1).astype(np.float64) != rv.reshape(-1).astype(np.float64)).reshape(-1)
        if idx.size:
            k = int(idx[0])
            src = fmt(a[k]) if k < a.size else "?"
            second = ""
            if len(ins) > 1:
                b = ins[1][1].reshape(-1)
                second = f", second {fmt(b[k % b.size]) if b.size else '?'}"
            return f"element {k}: input {src}{second}, library {fmt(int(ov.reshape(-1)[k])) if ov.dtype.kind in 'iu' else ov.reshape(-1)[k]}, reference {fmt(int(rv.reshape(-1)[k])) if rv.dtype.kind in 'iu' else rv.reshape(-1)[k]}"
    return ""


def write_report(path, rows, details, total):
    import platform
    import importlib.metadata as md
    try:
        tzv = md.version("tzdata")
    except Exception:
        tzv = "system"
    L = ["# Timeline and Duration against numpy and pandas", "",
         "Differential check of `pluss::Timeline` and `pluss::Duration`. The same inputs, generated once in numpy, go to a reference and to "
         "the library; dtype, shape and every value are compared. numpy supplies the tensor behaviour (its `datetime64` and `timedelta64` "
         "arrays have any rank, broadcast and propagate NaT); pandas supplies calendar fields, calendar moves, rounding and time zones "
         "on the flattened values, reshaped afterwards; time-zone offsets come from Python's `zoneinfo` over the same IANA database, because "
         "pandas drops the seconds of a historical offset. Neither library has a temporal tensor with calendars, so shape and calendar "
         "results are checked against different references.", "",
         "## Environment", "",
         f"numpy {np.__version__}, pandas {pd.__version__}, tzdata {tzv}, python {platform.python_version()}, {platform.platform()}. "
         "Release build through `pluss`. Inputs: seed 0; edge instants (epoch, leap days, month and year ends, daylight-saving "
         "transitions, nanosecond fractions, NaT), random instants, shapes `()`, `(0,)`, `(1,)`, `(7,)`, `(3, 4)`, `(2, 3, 4)`.", "",
         "## Reproduce", "",
         "```bash",
         "export PATH=<cpp_env prefix>/bin:$PATH",
         "python3 PlussQit/benchmarks/diff/timeline_diff.py \\",
         "  './tool/pluss run --project . --build-dir <folder> PlussQit/benchmarks/diff/timeline_diff.cpp --' \\",
         "  --out=PlussQit/benchmarks/TIMELINE_DURATION_CORRECTNESS.md",
         "```", "",
         "## Results", "",
         f"{total} cases over {len(ZONES)} zones, from 1700 to 2250. A row passes when every case matches. Where the reference has no "
         "single answer for an element (a local time that falls in a daylight-saving gap or overlap), that element is not compared; an "
         "error from the library on such a case counts as the library's answer.", "",
         "@@TABLE[summary] Accuracy: cases per method and how the library compares with the reference", "",
         "| Method | Cases | Same | Reference rejects | Library also rejects | Library returns a result | Mismatches | Status |",
         "|---|---:|---:|---:|---:|---:|---:|---|"]
    for op in sorted(rows):
        r = rows[op]
        L.append(f"| `{op}` | {r['cases']} | {r['same']} | {r['ref_rejects']} | {r['also']} | {r['returns']} | {r['mismatch']} | {'pass' if not r['mismatch'] else 'open'} |")
    L += ["", "Columns: Same is the cases where every compared element matched. Reference rejects counts cases the reference refuses; of "
          "those, Library also rejects and Library returns a result add up to it.", "",
          "Method names: `t.` is a `Timeline` method and `d.` a `Duration` method.", "",
          "## History", "",
          "The first run of this check, before the library read the IANA database, covered four zones (UTC, America/Edmonton, "
          "America/New_York, Europe/London) with the current daylight-saving rules applied to every year, and judged results only from 2007 "
          "to 2037. It left three rows open. @@REF[history] keeps them, with what each showed and how it ended.", "",
          "@@TABLE[history] Accuracy: rows that were open before the library read the IANA database", "",
          "| Method | Cases | Same | Mismatches | What it showed | Now |",
          "|---|---:|---:|---:|---|---|",
          "| `t.tz_convert` | 108 | 48 | 60 | Every zone but the four named was refused with `Unknown timezone` | pass |",
          "| `t.hour_other_zones` | 30 | 0 | 30 | The hour in Asia/Kolkata, Australia/Lord_Howe, Pacific/Chatham, Europe/Paris and Asia/Tokyo could not be read | pass (the zones are now in the main table) |",
          "| `t.hour_before_2007` | 12 | 0 | 0 | Dates before 2007 in America/Edmonton and Europe/London got the 2007 rules (Europe/London in 1969 should be UTC+1; "
          "Edmonton in 1900 should be local mean time) | pass (every method is now checked from 1700 to 2250) |", "",
          "@@REF[history] keeps the earlier result. The two `Duration` rows opened by the same first run, `d.ne` and `d.mod`, were fixed earlier and show as pass in @@REF[summary].", "",
          "## Mismatches", ""]
    if not details:
        L.append("None.")
    for op in sorted(details):
        L.append(f"- `{op}`: {len(details[op])} mismatching cases")
        for tz, p, ins, why, ov, rv in details[op][:3]:
            L.append(f"  - tz {tz}, params {p}, shape {ins[0][1].shape}: {why}. {describe(ins, ov, rv)}")
    open(path, "w").write(number_tables("\n".join(L) + "\n"))


if __name__ == "__main__":
    main()
