"""Compare the Series benchmark with eager CPU Torch on the same runner."""
import argparse
import csv
import statistics
import time

import torch


def median_us(fn, calls):
    fn()
    samples = []
    for _ in range(15):
        start = time.perf_counter_ns()
        for _ in range(calls):
            fn()
        samples.append((time.perf_counter_ns() - start) / (1000 * calls))
    return statistics.median(samples)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("source")
    parser.add_argument("output")
    parser.add_argument("--threads", type=int, required=True)
    args = parser.parse_args()
    torch.set_num_threads(args.threads)
    with open(args.source) as src, open(args.output, "w", newline="") as dst:
        lines = iter(src)
        header = next(line for line in lines if line.startswith("bits,n,"))
        out = csv.writer(dst)
        out.writerow(header.strip().split(",") + ["torch_us", "torch_tanh_us"])
        seen = set()
        for row in csv.reader(lines):
            if len(row) != 5 or row[0] not in ("32", "64"):
                continue
            bits, n = map(int, row[:2])
            seen.add((bits, n))
            dtype = torch.float32 if bits == 32 else torch.float64
            x = ((torch.arange(n) * 73) % 8192 - 4096).to(dtype) / 2048
            calls = max(1, 262144 // n)
            def eager():
                return (x * 2.0 + 1.0).exp()
            torch.testing.assert_close(eager(), (x.double()*2+1).exp().to(dtype),
                                       rtol=4*torch.finfo(dtype).eps, atol=0)
            out.writerow(row + [median_us(eager, calls), median_us(x.tanh, calls)])
        if len(seen) != 8:
            raise ValueError("Incomplete Series fusion benchmark")


if __name__ == "__main__":
    main()
