"""Shared pieces of the NodeK module parity run: cases, the torch and TensorFlow references, comparison, reporting.

A case describes one call of a NodeK module or loss: the inputs, the parameters it holds, and for each reference library
a function that computes the same thing. The runner (runner.cpp) computes the NodeK side from files; this file computes the
reference side with autograd, compares output, input gradients and parameter gradients, and records every difference.
"""

import json
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np

try:  # the references run on the CPU: the Metal plugin gives different float32 results for some layers
    import tensorflow as _tf
    _tf.config.set_visible_devices([], "GPU")
except Exception:
    pass

sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools" / "parity"))

NP_DTYPES = {"uint8": np.uint8, "float32": np.float32, "float64": np.float64, "int64": np.int64, "bool": np.bool_}
TOLERANCE = {"float32": 1e-4, "float64": 1e-9}
# TensorFlow evaluates erf, softplus and tanh-based formulas to about 1e-8 in float64 and 1e-3 in float32 at large inputs
# (the torch~tf rows of the report show it); its tolerance is set to that.
TF_TOLERANCE = {"float32": 5e-4, "float64": 3e-8}


def write_array(path, array):
    array = np.ascontiguousarray(array)
    with open(path, "wb") as file:
        file.write(f"{array.dtype.name} {array.ndim} {' '.join(map(str, array.shape))}\n".encode())
        file.write(array.tobytes())


def read_array(path):
    with open(path, "rb") as file:
        header = file.readline().decode().split()
        shape = [int(d) for d in header[2:2 + int(header[1])]]
        return np.frombuffer(file.read(), dtype=NP_DTYPES[header[0]]).reshape(shape).copy()


@dataclass
class Case:
    family: str                  # table the case belongs to, for example "activation"
    name: str                    # row label, for example "gelu (tanh)"
    kind: str                    # the runner's kind, for example act.gelu
    settings: dict               # key=value settings handed to the runner
    inputs: list                 # numpy arrays; floating ones are differentiated
    params: dict = field(default_factory=dict)  # parameter name -> numpy array
    torch: object = None         # torch(inputs..., params dict) -> tensor (or tuple of tensors)
    tf: object = None            # the same for TensorFlow
    dtype: str = "float64"
    what: str = ""               # one line saying what the case exercises
    tolerance: float = None
    backward: bool = True
    constants: tuple = ()        # input positions that are not differentiated (weights a library refuses to differentiate)
    tf_forward_only: bool = False
    tf_convention: str = ""      # why TensorFlow legitimately differs (a convention, not an error)
    tf_params_not_differentiated: bool = False  # TensorFlow side builds its layer from the values; no parameter gradients to compare
    constant_params: tuple = ()  # parameters or buffers that are not differentiated
    prop_shape: tuple = ()
    prop: object = None          # property check for random modules: prop(output, input_gradient, inputs, sens) -> (ok, note)


def _to_torch(array, track):
    import torch
    t = torch.from_numpy(array.copy())
    if track and t.dtype.is_floating_point:
        t.requires_grad_(True)
    return t


def reference_torch(case, sens):
    import torch
    xs = [_to_torch(a, case.backward and i not in case.constants) for i, a in enumerate(case.inputs)]
    ps = {k: _to_torch(v, case.backward and k not in case.constant_params) for k, v in case.params.items()}
    out = case.torch(*xs, **ps)
    outs = list(out) if isinstance(out, (tuple, list)) else [out]
    grads_x, grads_p = {}, {}
    if case.backward and sens is not None:
        total = (outs[0] * torch.from_numpy(sens)).sum()
        leaves = [(i, x) for i, x in enumerate(xs) if x.requires_grad] + [(k, p) for k, p in ps.items() if p.requires_grad]
        got = torch.autograd.grad(total, [t for _, t in leaves], allow_unused=True)
        for (key, _), g in zip(leaves, got):
            (grads_x if isinstance(key, int) else grads_p)[key] = None if g is None else g.numpy()
    return [o.detach().numpy() for o in outs], grads_x, grads_p


def reference_tf(case, sens):
    import tensorflow as tf
    xs = [tf.constant(a) for a in case.inputs]
    ps = {k: tf.constant(v) for k, v in case.params.items()}
    floating = [i for i, a in enumerate(case.inputs) if a.dtype.kind == "f" and i not in case.constants]
    with tf.GradientTape(persistent=True) as tape:
        for i in floating:
            tape.watch(xs[i])
        for k, p in ps.items():
            if k not in case.constant_params and not case.tf_params_not_differentiated:
                tape.watch(p)
        out = case.tf(*xs, **ps)
        outs = list(out) if isinstance(out, (tuple, list)) else [out]
        total = tf.reduce_sum(outs[0] * tf.constant(sens)) if case.backward and sens is not None and not case.tf_forward_only else None
    grads_x, grads_p = {}, {}
    if total is not None:
        for i in floating:
            g = tape.gradient(total, xs[i])
            grads_x[i] = None if g is None else np.asarray(tf.convert_to_tensor(g))
        for k, p in ps.items():
            if k in case.constant_params or case.tf_params_not_differentiated:
                continue
            g = tape.gradient(total, p)
            grads_p[k] = None if g is None else np.asarray(tf.convert_to_tensor(g))
    return [np.asarray(o) for o in outs], grads_x, grads_p


def relative(actual, expected):
    if actual.shape != expected.shape:
        return float("inf")
    if actual.size == 0:
        return 0.0
    a = actual.astype(np.float64)
    e = expected.astype(np.float64)
    return float(np.max(np.abs(a - e) / np.maximum(np.abs(e), 1.0)))


@dataclass
class Result:
    family: str
    name: str
    dtype: str
    library: str
    forward: float = None
    input_grad: float = None
    param_grad: float = None
    ok: bool = False
    note: str = ""
    convention: str = ""


def run(cases, runner, libraries=("torch", "tf"), seed=0, device="cpu"):
    """Runs every case through the runner once, then compares with each library that has a reference for it."""
    rng = np.random.default_rng(seed)
    results = []
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        lines, prepared = [], []
        for n, case in enumerate(cases):
            prefix = folder / f"c{n}"
            words = [case.kind, f"out={prefix}"]
            paths = []
            for i, a in enumerate(case.inputs):
                path = folder / f"c{n}_in{i}.bin"
                write_array(path, a)
                paths.append(str(path))
            if paths:
                words.append("in=" + ",".join(paths))
            for k, v in case.params.items():
                path = folder / f"c{n}_p_{k}.bin"
                write_array(path, v)
                words.append(f"p.{k}={path}")
            words += [f"{k}={v}" for k, v in case.settings.items()]
            sens = None
            if case.backward:
                # The output shape is learned from the first reference that has one.
                sens = "pending"
            lines.append((case, words, prefix))
        # Reference outputs fix the sensitivity shape, so compute them first, then write sens files.
        refs = []
        for n, (case, words, prefix) in enumerate(lines):
            per_lib = {}
            sens = None
            if case.prop is not None:
                sens = rng.standard_normal(case.prop_shape).astype(NP_DTYPES[case.dtype])
            for lib in libraries:
                fn = getattr(case, lib)
                if fn is None:
                    continue
                try:
                    if sens is None and case.backward:
                        probe = (reference_torch if lib == "torch" else reference_tf)(case, None)[0][0]
                        sens = rng.standard_normal(probe.shape).astype(NP_DTYPES[case.dtype]) if probe.size else probe
                    per_lib[lib] = (reference_torch if lib == "torch" else reference_tf)(case, sens)
                except Exception as error:  # a reference that cannot run is recorded, not hidden
                    per_lib[lib] = error
            if sens is not None:
                path = folder / f"c{n}_sens.bin"
                write_array(path, sens)
                words.append(f"sens={path}")
            refs.append(per_lib)
        listing = folder / "cases.txt"
        listing.write_text("\n".join(" ".join(w) for _, w, _ in lines) + "\n")
        import os
        subprocess.run([runner, str(listing)], check=True, env={**os.environ, "PLUSS_PARITY_DEVICE": device})
        for n, ((case, words, prefix), per_lib) in enumerate(zip(lines, refs)):
            error_file = Path(f"{prefix}.err")
            if all(lib in per_lib and not isinstance(per_lib[lib], Exception) for lib in ("torch", "tf")):
                a, b = per_lib["torch"], per_lib["tf"]
                gaps = [relative(np.asarray(a[0][0]), np.asarray(b[0][0]))]
                for key in a[1]:
                    if a[1][key] is not None and b[1].get(key) is not None:
                        gaps.append(relative(a[1][key], b[1][key]))
                results.append(Result(case.family, case.name, case.dtype, "torch~tf", forward=gaps[0],
                                      input_grad=max(gaps[1:]) if len(gaps) > 1 else None,
                                      ok=max(gaps) <= (case.tolerance or TF_TOLERANCE[case.dtype])))
            if case.prop is not None and not error_file.exists():
                gx0 = Path(f"{prefix}.gx0.bin")
                ok, note = case.prop(read_array(f"{prefix}.y.bin"), read_array(gx0) if gx0.exists() else None, case.inputs,
                                     read_array(folder / f"c{n}_sens.bin"))
                results.append(Result(case.family, case.name, case.dtype, "property", ok=ok, note=note))
            for lib, ref in per_lib.items():
                r = Result(case.family, case.name, case.dtype, lib)
                tol = case.tolerance or (TF_TOLERANCE if lib == 'tf' else TOLERANCE)[case.dtype]
                if isinstance(ref, Exception):
                    r.note = f"reference failed: {type(ref).__name__}: {str(ref)[:160]}"
                elif error_file.exists():
                    r.note = "pluss error: " + error_file.read_text()[:160]
                elif not Path(f"{prefix}.y.bin").exists():
                    r.note = "the runner wrote no output for this case (" + case.kind + ")"
                else:
                    outs, gx, gp = ref
                    ran_on = Path(f"{prefix}.device").read_text().strip() if Path(f"{prefix}.device").exists() else "?"
                    if ran_on != device:
                        r.note = f"ran on {ran_on}, not on {device}"
                        results.append(r)
                        continue
                    r.forward = relative(read_array(f"{prefix}.y.bin"), outs[0])
                    for j in range(1, len(outs)):
                        extra = Path(f"{prefix}.y{j}.bin")
                        r.forward = max(r.forward, relative(read_array(extra), outs[j])) if extra.exists() else float("inf")
                    ok = r.forward <= tol
                    gxs = []
                    for i, g in gx.items():
                        file = Path(f"{prefix}.gx{i}.bin")
                        if g is None:
                            continue
                        gxs.append(relative(read_array(file), g) if file.exists() else float("inf"))
                    gps = []
                    for k, g in gp.items():
                        file = Path(f"{prefix}.gp.{k}.bin")
                        if g is None:
                            continue
                        gps.append(relative(read_array(file), g) if file.exists() else float("inf"))
                    r.input_grad = max(gxs) if gxs else None
                    r.param_grad = max(gps) if gps else None
                    ok = ok and all(v <= tol for v in gxs + gps)
                    r.ok = ok
                    if not ok and lib == "tf" and case.tf_convention:
                        r.convention = case.tf_convention
                results.append(r)
    return results


def main(builders, description):
    import argparse
    parser = argparse.ArgumentParser(description=description)
    parser.add_argument("runner")
    parser.add_argument("--json", help="write every result here")
    parser.add_argument("--show", type=int, default=40)
    parser.add_argument("--device", choices=["cpu", "mps", "cuda"], default="cpu", help="run NodeK on this device; the references stay on the CPU")
    arguments = parser.parse_args()
    cases = []
    for build in builders:
        cases += build()
    if arguments.device == "mps":
        cases = [c for c in cases if c.dtype != "float64"]  # Metal has no 64-bit floating point
    results = run(cases, arguments.runner, device=arguments.device)
    if arguments.json:
        Path(arguments.json).write_text(json.dumps([r.__dict__ for r in results], indent=1))
    totals = {}
    for r in results:
        key = (r.family, r.library)
        totals.setdefault(key, [0, 0])
        totals[key][1] += 1
        totals[key][0] += r.ok
    for (family, library), (ok, n) in sorted(totals.items()):
        print(f"{family:14} {library:6} {ok}/{n}")
    bad = [r for r in results if not r.ok]
    for r in bad[:arguments.show]:
        print(f"  FAIL {r.family}/{r.name} [{r.dtype}] vs {r.library}: forward={r.forward} gx={r.input_grad} gp={r.param_grad} {r.note}")
    return 1 if bad else 0
