"""Negative checks for the release gate. These never run a compiler or publish artifacts."""
from copy import deepcopy
import unittest
import json
import series_cpu_regression as regression

from check_series_cpu import validate
from series_cpu_regression import compare, dtype_times

AUTO = """  [ok]   the test program ran
sum:       6
  Usable SIMD       avx2 f16c
  Built arithmetic  baseline avx2 avx512
  Dispatch request  auto
  FP32 add          avx2 [ok]
  FP64 add          avx2 [ok]
  FP16 add          f16c [ok]
  FP32 exp          avx2 [ok]
  MSharp CPU budget 1 (hardware 2, PLUSS_NUM_THREADS 1)
  BLAS provider     OpenBLAS 0.3.34 core=Zen threads=1
  LAPACK            enabled
"""


class Gates(unittest.TestCase):
    def test_peak_memory(self):
        records = [dict(bits=32, op="sum", m=1, n=n, k=0, median_us=1) for n in range(1,141)]
        records.append(dict(non_matrix_complete=True))
        def parse(*samples):
            rows = records + [dict(peak_rss_bytes=v) for v in samples]
            return regression.suite_times("\n".join(map(json.dumps, rows)))[0]
        self.assertEqual(parse(123456)["peak_rss_bytes"], 123456)
        for samples in ([], [0], [1, 2]):
            with self.assertRaises(ValueError):
                parse(*samples)

    def test_coverage(self):
        text = "input,operation,output,median_us\n"
        for d in regression.DTYPES:
            for op in regression.OPS:
                output = d
                if d.startswith("complex") and op in ("softmax", "log_softmax"):
                    output = "float32" if d == "complex64" else "float64"
                text += f"{d},{op},{output},1\n"
        cells = regression.coverage(text)
        self.assertEqual(len(cells), 272)
        self.assertEqual(cells["complex64", "amax"][1], "magnitude + phase")
        with self.assertRaises(ValueError):
            regression.coverage(text.replace("complex64,amax,complex64", "complex64,amax,rejected"))
        with self.assertRaises(ValueError):
            regression.coverage(text.replace("complex128,softmax,float64", "complex128,softmax,complex128"))
        self.assertEqual(cells["float16", "sqrt"][1], "FP32 tile")
        self.assertEqual(regression.family("int32", "sqrt", "float32"), "promoted FP32")
        with self.assertRaises(ValueError):
            regression.coverage(text.replace("float64,sqrt,float64", "float64,sqrt,rejected"))

    def test_extended(self):
        import csv
        from pathlib import Path
        with Path(__file__).with_name("series_cpu_contract.csv").open() as f:
            rows = list(csv.DictReader(f))
        text = "input,operation,output\n" + "".join(
            f"{d},{r['operation']},{r[d]}\n" for r in rows for d in regression.DTYPES)
        self.assertEqual(len(regression.extended_coverage(text)), 1768)
        for bad in (text + "bool,add,int64\n", text.replace("uint64,prod,uint64", "uint64,prod,rejected"),
                    text.replace("complex128,var,float64", "complex128,var,float32")):
            with self.assertRaises(ValueError):
                regression.extended_coverage(bad)

    def test_provider_loss(self):
        validate(AUTO, "auto", "Windows", "AMD64")
        for original, replacement in (("enabled", "portable solvers"), ("OpenBLAS", "None"),
                                      ("threads=1", "threads=4"), ("avx2 [ok]", "baseline [ok]"),
                                      ("f16c [ok]", "portable conversion [ok]"),
                                      ("baseline avx2 avx512", "baseline avx2"),
                                      ("[ok]", "[FAIL]"), ("sum:       6", "sum:       7")):
            with self.subTest(change=original), self.assertRaises(RuntimeError):
                validate(AUTO.replace(original, replacement), "auto", "Linux", "x86_64")

    def test_coverage(self):
        with self.assertRaises(ValueError):
            dtype_times("input,operation,output,median_us\nbool,mul,bool,0.6\n")

    def test_regression(self):
        ref = {"environment": {"host": "dedicated", "quick": False},
               "samples": {"add": [10, 10, 10], "sum": [10, 10, 10]}}
        now = deepcopy(ref)
        now["samples"]["sum"] = [10, 10, 100]
        self.assertEqual(compare(ref, now), [])
        now["samples"]["sum"] = [12, 12, 12]
        self.assertEqual(compare(ref, now), ["sum 1.200x"])
        for change in ("missing", "invalid", "short", "host"):
            other = deepcopy(ref)
            if change == "missing":
                del other["samples"]["add"]
            elif change == "invalid":
                other["samples"]["add"][0] = float("nan")
            elif change == "short":
                other["samples"]["add"].pop()
            else:
                other["environment"]["host"] = "other"
            with self.subTest(change=change), self.assertRaises(ValueError):
                compare(ref, other)


if __name__ == "__main__":
    unittest.main()
