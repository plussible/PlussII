"""Compare public operations on the same dtype audit input. Skip different promotions."""
import argparse
import csv
import math
from pathlib import Path
import statistics
import time

import torch

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("source", type=Path)
parser.add_argument("output", type=Path)
parser.add_argument("--threads", required=True, type=int)
args = parser.parse_args()
torch.set_num_threads(args.threads)

def input_for(name):
    dtype = getattr(torch, name)
    index = torch.arange(256*257)
    values = 1 + index % 2
    if name.startswith("complex"):
        values = torch.complex(values.double(), (index % 3 - 1).double()*.5)
    elif name == "bool":
        values = values > 1
    return values.to(dtype).reshape(256,257)


def operation(x, name):
    if name in ("add", "mul"):
        return lambda: getattr(x,name)(x)
    if name in ("softmax", "log_softmax"):
        return lambda: getattr(x,name)(1)
    return getattr(x, name)


def agrees(a,b,tolerance):
    return math.isclose(a,b,abs_tol=tolerance,rel_tol=tolerance) or (math.isnan(a) and math.isnan(b))


with args.source.open() as source, args.output.open("w", newline="") as dest:
    writer = csv.writer(dest)
    writer.writerow(["input","operation","output","pluss_us","torch_us","ratio","status"])
    inputs = {}
    seen = set()
    for r in csv.DictReader(source):
        name,op,out = r["input"],r["operation"],r["output"]
        if (name,op) in seen:
            raise ValueError("Duplicate operation")
        seen.add((name,op))
        prefix = [name,op,out,r["median_us"]]
        if out == "rejected":
            writer.writerow(prefix+["","","Pluss rejected"])
            continue
        try:
            if name not in inputs:
                inputs[name] = input_for(name)
            fn = operation(inputs[name],op)
            y = fn()
        except (RuntimeError,AttributeError,NotImplementedError,TypeError):
            writer.writerow(prefix+["","","Torch unavailable"])
            continue
        if str(y.dtype).removeprefix("torch.") != out:
            writer.writerow(prefix+["","","Different promotion"])
            continue
        value = complex(y.flatten()[0].item())
        tol = {"float16":.002,"bfloat16":.016,"float32":2e-6,"complex64":2e-6,
               "float64":1e-12,"complex128":1e-12,"float8_e4m3fn":.125,"float8_e5m2":.25}.get(out,0)
        if not (agrees(value.real,float(r["real"]),tol) and agrees(value.imag,float(r["imag"]),tol)):
            writer.writerow(prefix+["","","Sample mismatch"])
            continue
        samples = []
        for _ in range(7):
            start = time.perf_counter_ns()
            result = fn()
            samples.append((time.perf_counter_ns()-start)/1000.)
            del result
        t = statistics.median(samples)
        writer.writerow(prefix+[t,round(float(r["median_us"])/t,5),"Comparable sample"])
    if len(seen)!=272:
        raise ValueError("Incomplete dtype matrix")
