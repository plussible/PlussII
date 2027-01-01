"""Capture non-matrix Series timings. Compare only on an explicitly named stable host."""
import argparse
import csv
import json
import math
import os
from pathlib import Path
import platform
import statistics
import subprocess
import sys

DTYPES = set("""bool int8 int16 int32 int64 uint8 uint16 uint32 uint64 float8_e4m3fn
                float8_e5m2 float16 bfloat16 float32 float64 complex64 complex128""".split())
OPS = set("add mul sum mean amin amax sqrt exp log sin cos tanh relu sigmoid softmax log_softmax".split())



def source_revision():
    """The commit being measured. A build in a container can refuse git's ownership check, so the build's own record is the fallback."""
    try:
        return subprocess.check_output(["git", "rev-parse", "HEAD"], text=True, stderr=subprocess.DEVNULL).strip()
    except (subprocess.CalledProcessError, OSError):
        return os.environ.get("PLUSS_BUILD_REVISION") or os.environ.get("GITHUB_SHA") or "unknown"

def require(ok, message):
    if not ok:
        raise ValueError(message)


def positive(value):
    value = float(value)
    require(math.isfinite(value) and value > 0, f"invalid measurement {value}")
    return value


def extended_coverage(text):
    """Enforce every outcome, including promotion and explicitly tracked gaps."""
    with Path(__file__).with_name("series_cpu_contract.csv").open() as f:
        contract = list(csv.DictReader(f))
    expected = {(d, r["operation"]): r[d] for r in contract for d in DTYPES}
    require(len(contract) == 104 and len(expected) == 104 * len(DTYPES), "incomplete CPU contract")
    rows = list(csv.DictReader(text.splitlines()))
    actual = {(r["input"], r["operation"]): r["output"] for r in rows}
    require(len(rows) == len(actual) and actual.keys() == expected.keys(),
            "missing or duplicate extended coverage")
    for key, want in expected.items():
        require(actual[key] == want, f"{key}: got {actual[key]}, expected {want}")
        require(want in DTYPES or (want == "rejected" and key[1] not in OPS),
                f"invalid contract for {key}")
    return actual


def dtype_times(text):
    rows = list(csv.DictReader(text.splitlines()))
    keys = {(r["input"], r["operation"]) for r in rows}
    require(len(rows) == len(keys) and keys == {(d, op) for d in DTYPES for op in OPS},
            "missing or duplicate dtype coverage")
    times = {}
    for r in rows:
        d, op, out = r["input"], r["operation"], r["output"]
        require(out != "rejected", f"unexpected rejection {d}/{op}")
        if d.startswith("complex"):
            expected = d
            if op in ("softmax", "log_softmax"):
                expected = "float32" if d == "complex64" else "float64"
            require(out == expected, f"unexpected dtype for {d}/{op}, expected {expected}")
        require(out in DTYPES, f"unknown output dtype {out}")
        times[f"typed/{d}/{op}/{out}"] = positive(r["median_us"])
    return times


# Static kernel families for the dense 256 x 257 audit. These describe
# eligibility. Timing alone cannot establish instruction-level dispatch.
def family(dtype, op, output):
    if dtype.startswith("complex"):
        if op in ("amin", "amax"):
            return "magnitude + phase"
        if op in ("softmax", "log_softmax"):
            return "magnitude + real span"
        if op == "relu":
            return "component clamp"
    if op in ("amin", "amax"):
        return "dense extrema"
    if op == "sum":
        return "block reduction"
    if op == "mean":
        return "block reduction" if dtype == output else "promoted reduction"
    if op in ("add", "mul"):
        if dtype == "bool" and op == "add":
            return "promoted count"
        if dtype.startswith("float8"):
            return "lookup"
        if dtype.startswith("complex") and op == "mul":
            return "typed product"
        return "typed span"
    if op == "relu":
        if dtype.startswith("uint") or dtype == "bool":
            return "identity copy"
        return "dense clamp"
    if dtype.startswith("complex"):
        return {"log": "tile + atan2"}.get(op, "complex tile")
    if dtype != output:
        return "promoted FP32"
    if dtype.startswith("float8"):
        return "lookup"
    if dtype in ("float16", "bfloat16"):
        return "FP32 tile"
    return "real span"


def coverage(text):
    dtype_times(text)
    rows = list(csv.DictReader(text.splitlines()))
    return {(r["input"], r["operation"]): (r["output"], family(r["input"], r["operation"], r["output"]))
            for r in rows}


def write_coverage(path, cells):
    with path.open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["operation", *sorted(DTYPES)])
        for op in sorted(OPS):
            writer.writerow([op, *(f"{route} ({out})" for out, route in
                                   (cells[dtype, op] for dtype in sorted(DTYPES)))])


def suite_times(text):
    lines = [json.loads(line) for line in text.splitlines()]
    require(any(r.get("non_matrix_complete") for r in lines), "incomplete non-matrix suite")
    times = {}
    for r in lines:
        if "op" in r:
            key = "dense/{bits}/{op}/{m}/{n}/{k}".format(**r)
            require(key not in times, f"duplicate case {key}")
            times[key] = positive(r["median_us"])
    require(len(times) == 140, "incomplete FP32/64 benchmark")
    samples = [positive(row["peak_rss_bytes"]) for row in lines if "peak_rss_bytes" in row]
    require(len(samples) == 1, "expected exactly one peak memory measurement")
    times["peak_rss_bytes"] = samples[0]
    return times, lines[0]


def capture(args):
    out = args.output
    out.mkdir(parents=True, exist_ok=True)
    exe = Path("tool/pluss.exe" if os.name == "nt" else "tool/pluss").resolve()
    env = os.environ.copy()
    env["PLUSS_CPU_DISPATCH"] = "auto"
    for key in ("OPENBLAS_NUM_THREADS", "OMP_NUM_THREADS", "GOTO_NUM_THREADS", "OPENBLAS_CORETYPE"):
        env.pop(key, None)
    metadata = {"system": platform.system(), "arch": platform.machine(), "host": args.host,
                "compiler_flags": args.flags, "quick": args.quick}
    results = {}
    cells = None
    for workers in (1, 2):
        env["PLUSS_NUM_THREADS"] = str(workers)
        suite = []
        for iteration in range(args.rounds):
            def measure(target, *extra):
                command = [str(exe), "run", "--target", target, "--release",
                           "--build-dir", str(args.build_dir), *args.flags]
                if extra:
                    command += ["--", *extra]
                stem = out / f"{target}-{workers}-{iteration}"
                with stem.with_suffix(".log").open("w") as log:
                    result = subprocess.run(command, env=env, stdout=subprocess.PIPE, stderr=log,
                                            text=True, timeout=1800)
                stem.with_suffix(".txt").write_text(result.stdout)
                result.check_returncode()
                return result.stdout

            data, config = suite_times(measure("series_cpu_baseline", "--non-matrix",
                                               *(["--quick"] if args.quick else [])))
            require(metadata.setdefault("build", config) == config, "build changed during benchmark")
            if workers == 2 and iteration == 0:
                extended = measure("series_dtype_audit", "--extended")
                (out / "extended.csv").write_text(extended)
                extended_coverage(extended)
            typed = measure("series_dtype_audit")
            data.update(dtype_times(typed))
            current = coverage(typed)
            if cells is None:
                cells = current
                write_coverage(out / "coverage.csv", cells)
            require(current == cells, "dtype eligibility changed across runs")
            require(not suite or suite[0].keys() == data.keys(), "case inventory changed")
            suite.append(data)
        results.update({f"{workers}/{k}": [s[k] for s in suite] for k in suite[0]})
    record = {"environment": metadata, "samples": results,
              "revision": source_revision()}
    (out / "series.json").write_text(json.dumps(record, indent=2))
    print(f"Recorded {len(results)} metrics at {record['revision'][:9]}")
    return record


def compare(reference, candidate):
    env = reference["environment"]
    require(env == candidate["environment"] and env["host"] and not env["quick"],
            "use the same named, dedicated host and full benchmark configuration")
    previous, current = reference["samples"], candidate["samples"]
    require(previous and set(previous) == set(current), "benchmark coverage changed")
    failures = []
    for case, old in previous.items():
        new = current[case]
        require(min(len(old), len(new)) >= 3, "need at least three independent repetitions")
        baseline = statistics.median(map(positive, old))
        ratios = [positive(v) / baseline for v in new]
        if statistics.median(ratios) > 1.10 and sum(r > 1.10 for r in ratios) >= 3:
            failures.append(f"{case} {statistics.median(ratios):.3f}x")
    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--host", default="")
    parser.add_argument("--reference", type=Path)
    parser.add_argument("--rounds", type=int, default=3)
    parser.add_argument("--quick", action="store_true")
    parser.add_argument("flags", nargs=argparse.REMAINDER)
    args = parser.parse_args()
    if args.flags[:1] == ["--"]:
        args.flags.pop(0)
    require(args.rounds > 0, "positive repetition count required")
    ref = json.loads(args.reference.read_text()) if args.reference else None
    if args.reference:
        require(args.host and not args.quick and args.rounds >= 3, "a comparison needs a named host and three full rounds")
        require(args.reference.resolve() != (args.output / "series.json").resolve(), "refusing to overwrite reference")
    current = capture(args)
    if args.reference:
        failures = compare(ref, current)
        if failures:
            print("Repeatable Series regressions", *failures, sep="\n", file=sys.stderr)
            return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
