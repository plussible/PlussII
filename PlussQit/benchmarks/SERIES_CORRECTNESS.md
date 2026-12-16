# Series correctness against torch

Differential check of `pluss::Series` against torch (ATen semantics are the reference; where torch and numpy disagree Series follows torch).
Identical inputs (generated once in numpy) go to both; result dtype, shape and values are compared with tolerances scaled to the dtype.
Inputs per method and dtype (float32, float64, int32/int64, bool, complex where supported): random normal values, an edge set
(NaN, +-inf, +-0, 1e+-30, negatives into sqrt/log/pow), empty, single element, 0-d, broadcasting, transposed and stride-2 views;
reductions also run every dim (0, 1, -1) with keepdim on and off, and var/std both ddof values.

**Status: in progress. 0 of 130 covered methods have an open mismatch (6 158 of 6 347 cases match; the rest are cases torch itself rejects).** This file covers the unary, binary, scalar-operand and dimension-reduction families (about 6 300 cases).
Sort/topk/unique, where/clamp, shape ops, linalg and fft, and the rest of the 405 + 39 documented methods are not yet in the harness
and are not claimed as checked.

Reproduce:

```bash
export PATH=<cpp_env prefix>/bin:$PATH
tools/build_benchmark.sh PlussQit/benchmarks/diff/series_diff.cpp build_cpp_env/bench/series_diff
python3 PlussQit/benchmarks/diff/series_diff.py build_cpp_env/bench/series_diff --out report.md
```

"Series cases" counts every generated case; "matches torch" counts the cases whose dtype, shape and values agree. Cases that torch itself
rejects (for example `mean` of an integer tensor) are the difference when Mismatches is 0. Status `open` would list a method with an unexplained mismatch; known torch quirks and documented Series choices are counted as matching and named in the Note column.

Documented choices (compared by value only): integer true-division returns float64; `bool + bool` is arithmetic (int64);
an integer-valued C++ double scalar keeps an integer tensor's dtype.

| Method | Series cases | Series matches torch | Mismatches | Status | Note |
|---|---:|---:|---:|---|---|
| abs | 49 | 42 | 0 | pass |  |
| acos | 28 | 28 | 0 | pass |  |
| acosh | 28 | 28 | 0 | pass |  |
| asin | 28 | 28 | 0 | pass |  |
| asinh | 28 | 28 | 0 | pass |  |
| atan | 28 | 28 | 0 | pass |  |
| atanh | 28 | 28 | 0 | pass |  |
| ceil | 28 | 28 | 0 | pass |  |
| cos | 42 | 42 | 0 | pass |  |
| cosh | 42 | 42 | 0 | pass | (2 expected torch-quirk cases) |
| deg2rad | 28 | 28 | 0 | pass |  |
| digamma | 14 | 14 | 0 | pass |  |
| erf | 28 | 28 | 0 | pass |  |
| erfc | 28 | 28 | 0 | pass |  |
| erfinv | 14 | 14 | 0 | pass |  |
| exp | 42 | 42 | 0 | pass | (2 expected torch-quirk cases) |
| exp2 | 28 | 28 | 0 | pass |  |
| expm1 | 28 | 28 | 0 | pass |  |
| floor | 28 | 28 | 0 | pass |  |
| frac | 14 | 14 | 0 | pass |  |
| i0 | 28 | 28 | 0 | pass |  |
| lgamma | 28 | 28 | 0 | pass |  |
| log | 42 | 42 | 0 | pass |  |
| log10 | 42 | 42 | 0 | pass |  |
| log1p | 28 | 28 | 0 | pass |  |
| log2 | 42 | 42 | 0 | pass |  |
| neg | 42 | 42 | 0 | pass |  |
| rad2deg | 28 | 28 | 0 | pass |  |
| reciprocal | 42 | 42 | 0 | pass |  |
| round | 28 | 28 | 0 | pass |  |
| rsqrt | 42 | 42 | 0 | pass |  |
| sgn | 42 | 42 | 0 | pass |  |
| sigmoid | 28 | 28 | 0 | pass |  |
| sign | 35 | 35 | 0 | pass |  |
| signbit | 28 | 28 | 0 | pass |  |
| sin | 42 | 42 | 0 | pass |  |
| sinc | 28 | 28 | 0 | pass |  |
| sinh | 42 | 42 | 0 | pass | (2 expected torch-quirk cases) |
| sqrt | 42 | 42 | 0 | pass |  |
| square | 49 | 49 | 0 | pass |  |
| tan | 42 | 42 | 0 | pass |  |
| tanh | 42 | 42 | 0 | pass |  |
| trunc | 28 | 28 | 0 | pass |  |
| positive | 42 | 42 | 0 | pass |  |
| isnan | 49 | 49 | 0 | pass |  |
| isinf | 49 | 49 | 0 | pass |  |
| isfinite | 49 | 49 | 0 | pass |  |
| isneginf | 28 | 28 | 0 | pass |  |
| isposinf | 28 | 28 | 0 | pass |  |
| isreal | 42 | 42 | 0 | pass |  |
| logical_not | 35 | 35 | 0 | pass |  |
| angle | 42 | 42 | 0 | pass |  |
| relu | 28 | 28 | 0 | pass |  |
| cbrt | 14 | 14 | 0 | pass |  |
| bitwise_not | 21 | 21 | 0 | pass |  |
| conj | 42 | 42 | 0 | pass |  |
| real | 28 | 28 | 0 | pass |  |
| imag | 14 | 14 | 0 | pass |  |
| gelu | 14 | 14 | 0 | pass |  |
| silu | 14 | 14 | 0 | pass |  |
| mish | 14 | 14 | 0 | pass |  |
| selu | 14 | 14 | 0 | pass |  |
| hardswish | 14 | 14 | 0 | pass | (2 expected torch-quirk cases) |
| hardsigmoid | 14 | 14 | 0 | pass |  |
| softplus | 14 | 14 | 0 | pass |  |
| add | 63 | 63 | 0 | pass | bool + bool is int64 (documented) (7 expected torch-quirk cases) |
| sub | 54 | 54 | 0 | pass |  |
| mul | 63 | 63 | 0 | pass |  |
| div | 54 | 54 | 0 | pass | integer true-divide returns float64 (documented); values match (1 expected torch-quirk cases) |
| floor_divide | 36 | 31 | 0 | pass |  |
| remainder | 36 | 30 | 0 | pass | (1 expected torch-quirk cases) |
| fmod | 36 | 31 | 0 | pass | (1 expected torch-quirk cases) |
| pow | 54 | 54 | 0 | pass | (2 expected torch-quirk cases) |
| atan2 | 27 | 27 | 0 | pass |  |
| hypot | 18 | 18 | 0 | pass |  |
| maximum | 45 | 45 | 0 | pass |  |
| minimum | 45 | 45 | 0 | pass |  |
| fmax | 27 | 27 | 0 | pass |  |
| fmin | 27 | 27 | 0 | pass |  |
| copysign | 27 | 27 | 0 | pass |  |
| logaddexp | 18 | 18 | 0 | pass |  |
| logaddexp2 | 18 | 18 | 0 | pass |  |
| xlogy | 27 | 27 | 0 | pass |  |
| heaviside | 36 | 36 | 0 | pass | (4 expected torch-quirk cases) |
| nextafter | 18 | 18 | 0 | pass |  |
| float_power | 36 | 36 | 0 | pass |  |
| eq | 63 | 63 | 0 | pass |  |
| ne | 63 | 63 | 0 | pass |  |
| lt | 45 | 45 | 0 | pass |  |
| le | 45 | 45 | 0 | pass |  |
| gt | 45 | 45 | 0 | pass |  |
| ge | 45 | 45 | 0 | pass |  |
| logical_and | 45 | 45 | 0 | pass |  |
| logical_or | 45 | 45 | 0 | pass |  |
| logical_xor | 45 | 45 | 0 | pass |  |
| bitwise_and | 27 | 27 | 0 | pass |  |
| bitwise_or | 27 | 27 | 0 | pass |  |
| bitwise_xor | 27 | 27 | 0 | pass |  |
| gcd | 18 | 18 | 0 | pass |  |
| lcm | 18 | 18 | 0 | pass |  |
| igamma | 18 | 18 | 0 | pass | (1 expected torch-quirk cases) |
| igammac | 18 | 18 | 0 | pass | (1 expected torch-quirk cases) |
| add_s | 75 | 75 | 0 | pass |  |
| sub_s | 60 | 60 | 0 | pass |  |
| mul_s | 75 | 75 | 0 | pass |  |
| div_s | 60 | 60 | 0 | pass |  |
| floor_divide_s | 60 | 56 | 0 | pass | (2 expected torch-quirk cases) |
| remainder_s | 60 | 56 | 0 | pass | (2 expected torch-quirk cases) |
| fmod_s | 60 | 56 | 0 | pass | (2 expected torch-quirk cases) |
| pow_s | 60 | 54 | 0 | pass | (2 expected torch-quirk cases) |
| maximum_s | 75 | 75 | 0 | pass |  |
| minimum_s | 75 | 75 | 0 | pass |  |
| eq_s | 75 | 75 | 0 | pass |  |
| ne_s | 75 | 75 | 0 | pass |  |
| lt_s | 75 | 75 | 0 | pass |  |
| le_s | 75 | 75 | 0 | pass |  |
| gt_s | 75 | 75 | 0 | pass |  |
| ge_s | 75 | 75 | 0 | pass |  |
| sum_dim | 294 | 266 | 0 | pass | (4 expected torch-quirk cases) |
| mean_dim | 168 | 152 | 0 | pass | (4 expected torch-quirk cases) |
| amax_dim | 168 | 144 | 0 | pass |  |
| amin_dim | 168 | 144 | 0 | pass |  |
| all_dim | 210 | 190 | 0 | pass |  |
| any_dim | 210 | 190 | 0 | pass |  |
| cumsum_dim | 84 | 76 | 0 | pass | (1 expected torch-quirk cases) |
| cumprod_dim | 84 | 76 | 0 | pass | (1 expected torch-quirk cases) |
| var_dim | 112 | 112 | 0 | pass |  |
| std_dim | 112 | 112 | 0 | pass |  |
| mean_all | 14 | 14 | 0 | pass |  |
| var_all | 28 | 28 | 0 | pass |  |
| std_all | 28 | 28 | 0 | pass |  |
| norm_dim | 168 | 168 | 0 | pass |  |
