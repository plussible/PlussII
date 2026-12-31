"""Run the actual staged CLI from outside the checkout. No installed SDK is needed."""
import argparse
import os
from pathlib import Path
import platform
import re
import subprocess
import tempfile


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def field(report, label):
    matches = re.findall(r"^  " + re.escape(label) + r"[ \t]+(.+)$", report, re.M)
    require(len(matches) == 1, f"missing or duplicate doctor field {label}")
    return matches[0].strip()


def validate(report, request, system, machine):
    require("[FAIL]" not in report and "the test program ran" in report, "doctor did not run its SDK probe")
    require(re.search(r"^sum:\s+6$", report, re.M), "wrong Series sum")
    require(field(report, "Dispatch request") == ("unknown" if request == "invalid" else request),
            "dispatch override was ignored")
    arm = machine.lower() in ("aarch64", "arm64")
    apple = system == "Darwin"
    usable = field(report, "Usable SIMD").split()
    built = field(report, "Built arithmetic").split()
    if request in ("baseline", "invalid"):
        target = "baseline"
    elif apple:
        target = "accelerate"
    elif arm:
        target = "neon"
    else:
        target = "avx512" if "avx512f" in usable else "avx2"
    require(target in built, f"missing compiled route {target}")
    if target in ("neon", "avx2"):
        require(target in usable, f"unavailable route {target}")
    if request == "auto":
        require("[warn]" not in report, "unexpected automatic fallback")
        if not arm and not apple:
            require({"avx2", "avx512"} <= set(built), "incomplete x64 build")
    if request == "invalid":
        require("unrecognized" in report, "missing override warning")
    if request == "baseline":
        require("Baseline forced" in report, "missing intentional fallback reason")
    for key in ("FP32 add", "FP64 add"):
        require(field(report, key) == target + " [ok]", f"unexpected {key} route")
    half = "portable conversion"
    if target != "baseline":
        if arm:
            half = "neon"
        elif not apple and "f16c" in usable:
            half = "f16c"
    require(field(report, "FP16 add") == half + " [ok]", "unexpected FP16 route")
    math = ("neon" if arm else "baseline") if target == "accelerate" else target
    require(field(report, "FP32 exp") == math + " [ok]", "unexpected math route")
    require(field(report, "MSharp CPU budget").startswith("1 ("), "worker limit ignored")
    blas = field(report, "BLAS provider")
    if apple:
        require(blas == "Accelerate", "missing Accelerate")
    else:
        require(re.fullmatch(r"OpenBLAS .+ core=\S+ threads=1", blas), "missing OpenBLAS or wrong thread count")
    require(field(report, "LAPACK") == "enabled", "missing LAPACK")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prefix", type=Path)
    parser.add_argument("--logs", type=Path, required=True)
    args = parser.parse_args()
    args.logs.mkdir(parents=True, exist_ok=True)
    cli = args.prefix.resolve() / "bin" / ("pluss.exe" if os.name == "nt" else "pluss")
    with tempfile.TemporaryDirectory(prefix="series-doctor-") as temp:
        env = os.environ.copy()
        for key in ("PLUSS_DEPS", "OPENBLAS_NUM_THREADS", "GOTO_NUM_THREADS", "OMP_NUM_THREADS",
                    "OPENBLAS_CORETYPE", "PLUSS_SDK_PREFIX"):
            env.pop(key, None)
        env.update(PLUSS_CACHE_DIR=temp, PLUSS_NUM_THREADS="1")
        for mode in ("auto", "baseline", "invalid"):
            env["PLUSS_CPU_DISPATCH"] = mode
            result = subprocess.run([str(cli), "doctor"], cwd=temp, env=env, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, errors="replace", timeout=300)
            (args.logs / f"doctor-{mode}.log").write_text(result.stdout, encoding="utf-8")
            print(result.stdout, flush=True)
            result.check_returncode()
            validate(result.stdout, mode, platform.system(), platform.machine())


if __name__ == "__main__":
    main()
