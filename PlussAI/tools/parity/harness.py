"""The Python side of a parity or timing run (runner.h is the other): tensor files, cases, comparison and report.

Integer results must be identical; float results must agree to rounding. Used by NodeK/parity (against torch) and
NodeV/parity (against torchvision).
"""

import argparse
import json
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import numpy as np
import torch

FLOAT_TOLERANCE = {torch.float32: 2e-5, torch.float64: 1e-12}
DTYPES = {"uint8": np.uint8, "uint16": np.uint16, "float32": np.float32, "float64": np.float64, "int64": np.int64, "bool": np.bool_}


def write_tensor(path, tensor):
    array = np.ascontiguousarray(tensor.detach().cpu().numpy())
    with open(path, "wb") as file:
        file.write(f"{array.dtype.name} {array.ndim} {' '.join(map(str, array.shape))}\n".encode())
        file.write(array.tobytes())


def read_tensor(path):
    with open(path, "rb") as file:
        header = file.readline().decode().split()
        shape = [int(d) for d in header[2:2 + int(header[1])]]
        array = np.frombuffer(file.read(), dtype=DTYPES[header[0]]).reshape(shape)
    return torch.from_numpy(array.copy())


class Cases:
    def __init__(self, folder, device="cpu", host_ops=()):
        self.device, self.host_ops = device, tuple(host_ops)
        self.folder = Path(folder)
        self.lines, self.checks, self.inputs = [], [], 0

    def tensor(self, value):
        self.inputs += 1
        path = self.folder / f"in{self.inputs}.bin"
        write_tensor(path, value)
        return path

    def add(self, label, op, x, expected, gradient=None, ties=None, tolerance=None, **settings):
        if self.device != "cpu" and op in self.host_ops:
            return
        if self.device == "mps" and torch.float64 in (x.dtype, expected.dtype):
            return
        n = len(self.lines)
        out = self.folder / f"out{n}.bin"
        words = [op, f"in={self.tensor(x)}", f"out={out}"] + [f"{k}={v}" for k, v in settings.items()]
        grad_path = None
        if gradient is not None:
            sensitivity, expected_gradient = gradient
            grad_path = self.folder / f"grad{n}.bin"
            words += [f"sens={self.tensor(sensitivity)}", f"grad={grad_path}"]
        self.lines.append(" ".join(words))
        self.checks.append((f"{op} {label}", out, expected, grad_path, None if gradient is None else gradient[1], ties, tolerance))


def difference(actual, expected, tolerance=None):
    """None when they agree, otherwise a description of how they do not."""
    if actual.shape != expected.shape:
        return f"shape {tuple(actual.shape)} instead of {tuple(expected.shape)}"
    if actual.numpy().dtype != expected.detach().numpy().dtype:
        return f"dtype {actual.dtype} instead of {expected.dtype}"
    if expected.dtype.is_floating_point:
        gap = (actual - expected).abs()
        scale = expected.abs().clamp(min=1.0)
        worst = float((gap / scale).max()) if gap.numel() else 0.0
        return None if worst <= (tolerance or FLOAT_TOLERANCE[expected.dtype]) else f"relative difference {worst:.2e}"
    gap = (actual.to(torch.int64) - expected.to(torch.int64)).abs()
    wrong = int((gap != 0).sum())
    return None if wrong == 0 else f"{wrong} of {gap.numel()} values differ, by up to {int(gap.max())}"


def random_image(shape, dtype, seed):
    generator = torch.Generator().manual_seed(seed)
    if dtype == torch.uint8:
        return torch.randint(0, 256, shape, dtype=torch.uint8, generator=generator)
    if dtype == torch.uint16:
        return torch.from_numpy(np.random.default_rng(seed).integers(0, 65536, shape, dtype=np.uint16))
    return torch.rand(shape, dtype=dtype, generator=generator)


def compare(description, builders, host_ops=()):
    """Builds the cases, runs them through the program named on the command line, and reports. Returns the exit code.

    With --device the operations run on that GPU and are compared with torch on the CPU; `host_ops` work on the host and
    are then left out, as is Float64 on mps.
    """
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("runner", help="path of the parity runner")
    parser.add_argument("--device", choices=["cpu", "mps", "cuda"], default="cpu")
    parser.add_argument("--show", type=int, default=40, help="how many failures to list")
    parser.add_argument("--json", help="a file to write the totals and the failures to")
    arguments = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        cases = Cases(folder, arguments.device, host_ops)
        for build in builders:
            build(cases)
        listing = Path(folder) / "cases.txt"
        listing.write_text("\n".join(cases.lines) + "\n")
        subprocess.run([arguments.runner, str(listing), arguments.device], check=True)

        failures = []
        totals = {}
        for label, out, expected, grad_path, expected_gradient, ties, tolerance in cases.checks:
            group = label.split()[0]
            totals[group] = totals.get(group, [0, 0])
            totals[group][1] += 1
            error = Path(f"{out}.err")
            if error.exists():
                failures.append(f"{label}: {error.read_text()}")
                continue
            actual = read_tensor(out)
            if ties is not None and actual.shape == expected.shape:
                near = ties & ((actual.to(torch.int64) - expected.to(torch.int64)).abs() <= 1)
                # torch.where has no 16-bit kernel.
                actual = torch.where(near, expected.to(torch.int32), actual.to(torch.int32)).to(expected.dtype)
            problem = difference(actual, expected, tolerance)
            if problem is None and grad_path is not None:
                gradient_problem = difference(read_tensor(grad_path), expected_gradient)
                problem = None if gradient_problem is None else f"gradient: {gradient_problem}"
            if problem is None:
                totals[group][0] += 1
            else:
                failures.append(f"{label}: {problem}")
    if arguments.json:
        Path(arguments.json).write_text(json.dumps({"device": arguments.device, "totals": totals, "failures": failures}, indent=1))
    for group, (agreed, total) in totals.items():
        print(f"{group:14} {agreed}/{total}")
    for failure in failures[:arguments.show]:
        print("  " + failure)
    if len(failures) > arguments.show:
        print(f"  ... and {len(failures) - arguments.show} more")
    return 1 if failures else 0


def best(function, repeat, device):
    result = float("inf")
    for _ in range(repeat):
        start = time.perf_counter()
        function()
        if device != "cpu":
            getattr(torch, device).synchronize()
        result = min(result, (time.perf_counter() - start) * 1000)
    return result


def benchmark(description, cases, host_ops=()):
    """Times each (name, op, input, torch function or None, settings) of cases(device) on both sides, in milliseconds
    (the best of --repeat runs, with each library's default thread count)."""
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("runner", help="path of the parity runner")
    parser.add_argument("--repeat", type=int, default=30)
    parser.add_argument("--device", choices=["cpu", "mps", "cuda"], default="cpu")
    arguments = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        names, lines, reference = [], [], []
        for name, op, x, function, settings in cases(arguments.device):
            if arguments.device != "cpu" and op in host_ops:
                continue
            n = len(names)
            source = folder / f"in{n}.bin"
            write_tensor(source, x)
            words = [op, f"in={source}", f"out={folder / f'out{n}.bin'}", f"repeat={arguments.repeat}"]
            lines.append(" ".join(words + [f"{k}={v}" for k, v in settings.items()]))
            names.append(name)
            try:
                if function is None:
                    raise NotImplementedError
                reference.append(best(function, arguments.repeat, arguments.device))
            except (RuntimeError, NotImplementedError):
                reference.append(float("nan"))  # torch has no such kernel on this device
        listing = folder / "cases.txt"
        listing.write_text("\n".join(lines) + "\n")
        output = subprocess.run([arguments.runner, str(listing), arguments.device], check=True, capture_output=True,
                                text=True).stdout
        times = {Path(line.split()[0]).name: float(line.split()[1]) for line in output.splitlines()}
    print(f"{'':38}{'pluss':>10}{'torch':>10}{'ratio':>8}")
    for n, name in enumerate(names):
        mine = times.get(f"out{n}.bin", float("nan"))
        print(f"{name:38}{mine:10.3f}{reference[n]:10.3f}{mine / reference[n]:8.2f}")
