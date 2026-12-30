"""Collect Pluss CPU benchmark logs and optional host comparisons."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
repo = here.parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output", type=Path, help="a new directory for this run")
parser.add_argument("--revision", required=True, help="commit and any local changes")
parser.add_argument("--cli", default="pluss", help="Pluss CLI for the source tree")
parser.add_argument("--build-dir", type=Path)
parser.add_argument("--sdk-cli", help="optional installed Pluss CLI for the previous build")
parser.add_argument("--workers", type=int, help="match Series and Torch worker limits for non-matrix runs")
parser.add_argument("--non-matrix", action="store_true", help="exclude Series and direct BLAS products")
parser.add_argument("--quick", action="store_true")
parser.add_argument("--runs", type=int, default=3)
parser.add_argument("--series-only", action="store_true", help="omit Python library comparisons and binary dumps")
args = parser.parse_args()
if args.workers is not None and (args.workers < 1 or not args.non_matrix):
    parser.error("--workers needs a positive count and --non-matrix")
if args.runs < 1:
    parser.error("--runs must be positive")
output = args.output.resolve()
output.mkdir(parents=True, exist_ok=True)
if any(output.iterdir()):
    parser.error("output directory must be empty")


def cli(name):
    found = shutil.which(name)
    if not found:
        raise SystemExit(f"Cannot locate {name}")
    return str(Path(found).absolute())


current = [cli(args.cli), "run", "--target", "series_cpu_baseline", "--release"]
if args.build_dir:
    current.extend(["--build-dir", str(args.build_dir.resolve())])
commands = {"current": current}
if args.sdk_cli:
    sdk = cli(args.sdk_cli)
    label = subprocess.check_output([sdk, "--version"], text=True).strip()
    commands["sdk"] = [sdk, "run", "series_cpu_baseline.cpp", "--release"]

for policy in ("default", "serial"):
    env = os.environ.copy()
    if args.workers:
        count = str(args.workers if policy == "default" else 1)
        env.update(PLUSS_NUM_THREADS=count, OMP_NUM_THREADS=count, MKL_NUM_THREADS=count)
    flags = ["--quick"] if args.quick else []
    if args.non_matrix:
        flags.append("--non-matrix")
    if policy == "serial":
        flags.append("--serial")
        for key in ("VECLIB_MAXIMUM_THREADS", "MKL_NUM_THREADS", "OPENBLAS_NUM_THREADS",
                    "OPENBLAS_DEFAULT_NUM_THREADS", "OMP_NUM_THREADS", "BLIS_NUM_THREADS"):
            env[key] = "1"
    with tempfile.TemporaryDirectory(prefix="series-sdk-") as temp:
        if args.sdk_cli:
            shutil.copyfile(here / "series_cpu_baseline.cpp", Path(temp) / "series_cpu_baseline.cpp")
        for i in range(1, args.runs + 1):
            for name in (commands if i % 2 else reversed(commands)):
                path = output / f"{policy}-{name}-{i}.log"
                cmd = commands[name] + ["--"] + flags
                if i == 1 and not args.series_only:
                    cmd.extend(["--values", str(path.with_suffix(".bin"))])
                with path.open("w") as log:
                    subprocess.run(cmd, cwd=repo if name == "current" else temp,
                                   env=env, stdout=log, check=True)
    if not args.series_only:
        cmd = [sys.executable, str(here / "series_cpu_compare.py"), str(output),
               policy, str(output / f"{policy}.json"), "--runs", str(args.runs),
               "--revision", args.revision]
        if args.sdk_cli:
            cmd.extend(["--sdk", label])
        subprocess.run(cmd, env=env, check=True)
