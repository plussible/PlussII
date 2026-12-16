# Series correctness against torch

These results are for the **CPU**, measured on macOS. The GPU platforms (MPS, CUDA) are not covered by this report.

Differential check of `pluss::Series` against torch (ATen semantics are the reference; where torch and numpy disagree Series follows torch).
Identical inputs (generated once in numpy) go to both; result dtype, shape and values are compared with tolerances scaled to the dtype.
Inputs per method and dtype (float32, float64, int32/int64, bool, complex where supported): random normal values, an edge set
(NaN, +-inf, +-0, 1e+-30, negatives into sqrt/log/pow), empty, single element, 0-d, broadcasting, transposed and stride-2 views;
reductions and scans also run every dim (0, 1, -1) with keepdim on and off, var/std both ddof values, and the ordering ops use a stable reference.

**Status: complete for the documented surface.** 448 harness entries (14 257 cases) cover unary, binary, scalar-operand, reduction, scan, ordering, selection, linear-algebra, transform, signal, set, grouped, indexing, in-place, factory and random-generation methods; none has an unexplained mismatch. Random generators are checked against their distributions (Kolmogorov-Smirnov for continuous laws, chi-square for discrete ones) rather than element by element. The checklist at the end lists every documented page and how it was checked. Totals: n/a 51, pass 391, unverified 2 (of 444 pages)

Reproduce:

```bash
export PATH=<cpp_env prefix>/bin:$PATH
tools/build_benchmark.sh PlussQit/benchmarks/diff/series_diff.cpp build_cpp_env/bench/series_diff
python3 PlussQit/benchmarks/diff/series_diff.py build_cpp_env/bench/series_diff --out report.md
python3 PlussQit/benchmarks/diff/checklist.py report.md PlussQit/docs/sphinx/api > checklist.md
```

## How to read the results

Each row of the table below is one method, or one form of a method. The harness builds a set of test inputs for it, gives the same
inputs to torch and to Series, and compares the answers. A **case** is one such input: one dtype, one shape and one set of
arguments. Every case ends in exactly one of five outcomes, and the columns are those outcomes, so the five add up to Cases.

| Column | What it counts |
|---|---|
| **Method** | The method. |
| **Form** | Which overload or call form the row covers. Empty when the method has one form. `number as second operand` is the form where the second argument is a plain number rather than a Series, for example `add(x, 2.5)` next to `add(x, y)`. `along a dim` is the form that takes a `dim` argument, for example `sum(x, dim)` next to `sum(x)`. |
| **Cases** | The number of test inputs run for this row. |
| **Same as torch** | Cases where torch returned an answer and Series returned the same dtype, the same shape and the same values, within a tolerance scaled to the dtype. |
| **Known differences** | Cases where torch returned an answer and Series returned a different one on purpose, or because torch itself is inconsistent there. Each is listed with its reason in the next section; for example a float32 sum over values from 1e-30 to 1e30 adds them in a different order, so the last digits differ. These are the only cases where the two libraries are known to disagree, and each one is reviewed, not hidden. |
| **Torch rejects** | Cases where torch refuses the input and raises an error, such as a `dim` that does not exist for the shape (`sum` along `dim=1` of a 0-d tensor) or an integer division by zero. There is no torch answer to compare with, so these are not counted as matches or as mismatches. |
| **Series also rejects** | Of the torch-rejected cases, those where Series refuses too, with a `pluss::Error`. |
| **Series returns a result** | Of the torch-rejected cases, those where Series returns a result instead of an error. This is not a failure, because torch gave nothing to disagree with, but it shows where Series is more permissive than torch. The two columns add up to Torch rejects. |
| **Mismatches** | Cases where torch returned an answer and Series gave a different one with no reason on the known list, or crashed. Zero means Series agrees with torch wherever torch gives an answer, apart from the known differences. A method with any mismatch has the status `open`. |
| **Status** | `pass` when Mismatches is 0. |

For every row: Cases = Same as torch + Known differences + Torch rejects + Mismatches.

### Known differences

These are every known difference the harness accepts (the list is `EXPECTED` in `diff/series_diff.py`).

- **Different infinity and NaN conventions.** Complex `exp`, `cosh`, `sinh`, `div`, `pow` and `prod` with infinite or NaN parts; `pow(-inf, -0.5)` (torch gives NaN, Series follows C99 and gives 0); `hardswish(-inf)` (torch computes -inf * 0 = NaN, the limit and Series give 0); `fmod` and `remainder` of -3e38 by 1e-30 (torch gives NaN, the exact result is finite); `igamma`/`igammac` at 3e38 (torch gives NaN from a failed series, the value is 0 or 1); the quantile through an infinity; `cumprod` with 0 times infinity.
- **Order of summation.** Float32 and complex64 sums, means and prefix sums over values spanning 1e-30 to 1e30 round differently. Series accumulates a float32 prefix sum in double.
- **Documented Series choices.** `bool + bool` is arithmetic and returns int64 (torch gives logical or); `heaviside(NaN, v)` is NaN (torch gives 0); `unique` merges all NaNs into one (torch keeps each); integer `fmod`, `remainder` and `floor_divide` by a float zero on an empty tensor return float; an integer `addcmul` with a fractional value computes in float; `count(false)` is defined for boolean Series only.
- **Torch is more permissive.** `cummax` and `cummin` along `dim=1` of a 0-d input: torch accepts it with no range check, Series requires `dim` in [-1, 0].
- **Reference limitation.** `nanvar` and `nanstd` of a lane that holds an infinity: the independent reference drops the NaN that `inf - inf` produces, and Series reports NaN.

Documented choices (compared by value only): integer true-division returns float64; `bool + bool` is arithmetic (int64);
an integer-valued C++ double scalar keeps an integer tensor's dtype; `heaviside(NaN)` is NaN; `unique` merges NaNs (numpy), torch keeps each.
`histc` returns int64 counts; `logical_not_` rewrites numeric input as boolean; `nanvar`/`nanstd` are population statistics (no `ddof`);
the DCT and DST are `sum x cos(...)` / `sum x sin(...)` without the factor 2 of the common type-II convention, and their inverses carry the matching scale;
`where(condition, number, number)` and the simple `rand_btw` overload return float64; `count(false)` is defined for boolean Series only;
`scatter_reduce` and `index_reduce` follow ATen. Bessel functions of non-integer order, which lost all accuracy for large arguments, now use
Temme/Steed expansions (J, Y, I, K) and the Hankel expansion past x = 2000.

## Per-method results

In all, 448 rows and 14 257 cases: 13 424 are the same as torch, 103 are known differences, 730 are rejected by torch (Series also rejects 597 of those and returns a result for 133), and there are 0 mismatches.

| Method | Form | Cases | Same as torch | Known differences | Torch rejects | Series also rejects | Series returns a result | Mismatches | Status |
|---|---|---:|---:|---:|---:|---:|---:|---:|---|
| abs |  | 49 | 42 | 0 | 7 | 7 | 0 | 0 | pass |
| acos |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| acosh |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| asin |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| asinh |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| atan |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| atanh |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| ceil |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| cos |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| cosh |  | 42 | 40 | 2 | 0 | 0 | 0 | 0 | pass |
| deg2rad |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| digamma |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| erf |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| erfc |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| erfinv |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| exp |  | 42 | 40 | 2 | 0 | 0 | 0 | 0 | pass |
| exp2 |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| expm1 |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| floor |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| frac |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| i0 |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| lgamma |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| log |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| log10 |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| log1p |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| log2 |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| neg |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| rad2deg |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| reciprocal |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| round |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| rsqrt |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| sgn |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| sigmoid |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| sign |  | 35 | 35 | 0 | 0 | 0 | 0 | 0 | pass |
| signbit |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| sin |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| sinc |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| sinh |  | 42 | 40 | 2 | 0 | 0 | 0 | 0 | pass |
| sqrt |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| square |  | 49 | 49 | 0 | 0 | 0 | 0 | 0 | pass |
| tan |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| tanh |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| trunc |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| positive |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| isnan |  | 49 | 49 | 0 | 0 | 0 | 0 | 0 | pass |
| isinf |  | 49 | 49 | 0 | 0 | 0 | 0 | 0 | pass |
| isfinite |  | 49 | 49 | 0 | 0 | 0 | 0 | 0 | pass |
| isneginf |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| isposinf |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| isreal |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| logical_not |  | 35 | 35 | 0 | 0 | 0 | 0 | 0 | pass |
| angle |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| relu |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| cbrt |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_not |  | 21 | 21 | 0 | 0 | 0 | 0 | 0 | pass |
| conj |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| real |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| imag |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| gelu |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| silu |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| mish |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| selu |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| hardswish |  | 14 | 12 | 2 | 0 | 0 | 0 | 0 | pass |
| hardsigmoid |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| softplus |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| add |  | 63 | 56 | 7 | 0 | 0 | 0 | 0 | pass |
| sub |  | 54 | 54 | 0 | 0 | 0 | 0 | 0 | pass |
| mul |  | 63 | 63 | 0 | 0 | 0 | 0 | 0 | pass |
| div |  | 54 | 53 | 1 | 0 | 0 | 0 | 0 | pass |
| floor_divide |  | 36 | 31 | 0 | 5 | 0 | 5 | 0 | pass |
| remainder |  | 36 | 29 | 1 | 6 | 0 | 6 | 0 | pass |
| fmod |  | 36 | 30 | 1 | 5 | 0 | 5 | 0 | pass |
| pow |  | 54 | 52 | 2 | 0 | 0 | 0 | 0 | pass |
| atan2 |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| hypot |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| maximum |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| minimum |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| fmax |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| fmin |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| copysign |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| logaddexp |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| logaddexp2 |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| xlogy |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| heaviside |  | 36 | 32 | 4 | 0 | 0 | 0 | 0 | pass |
| nextafter |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| float_power |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| eq |  | 63 | 63 | 0 | 0 | 0 | 0 | 0 | pass |
| ne |  | 63 | 63 | 0 | 0 | 0 | 0 | 0 | pass |
| lt |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| le |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| gt |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| ge |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| logical_and |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| logical_or |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| logical_xor |  | 45 | 45 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_and |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_or |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_xor |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| gcd |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| lcm |  | 18 | 18 | 0 | 0 | 0 | 0 | 0 | pass |
| igamma |  | 18 | 17 | 1 | 0 | 0 | 0 | 0 | pass |
| igammac |  | 18 | 17 | 1 | 0 | 0 | 0 | 0 | pass |
| add | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| sub | number as second operand | 60 | 60 | 0 | 0 | 0 | 0 | 0 | pass |
| mul | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| div | number as second operand | 60 | 60 | 0 | 0 | 0 | 0 | 0 | pass |
| floor_divide | number as second operand | 60 | 54 | 2 | 4 | 0 | 4 | 0 | pass |
| remainder | number as second operand | 60 | 54 | 2 | 4 | 0 | 4 | 0 | pass |
| fmod | number as second operand | 60 | 54 | 2 | 4 | 0 | 4 | 0 | pass |
| pow | number as second operand | 60 | 52 | 2 | 6 | 0 | 6 | 0 | pass |
| maximum | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| minimum | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| eq | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| ne | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| lt | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| le | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| gt | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| ge | number as second operand | 75 | 75 | 0 | 0 | 0 | 0 | 0 | pass |
| sum | along a dim | 294 | 262 | 4 | 28 | 14 | 14 | 0 | pass |
| mean | along a dim | 168 | 148 | 4 | 16 | 8 | 8 | 0 | pass |
| amax | along a dim | 168 | 144 | 0 | 24 | 16 | 8 | 0 | pass |
| amin | along a dim | 168 | 144 | 0 | 24 | 16 | 8 | 0 | pass |
| all | along a dim | 210 | 190 | 0 | 20 | 10 | 10 | 0 | pass |
| any | along a dim | 210 | 190 | 0 | 20 | 10 | 10 | 0 | pass |
| cumsum | along a dim | 84 | 75 | 1 | 8 | 8 | 0 | 0 | pass |
| cumprod | along a dim | 84 | 75 | 1 | 8 | 8 | 0 | 0 | pass |
| var | along a dim | 112 | 112 | 0 | 0 | 0 | 0 | 0 | pass |
| std | along a dim | 112 | 112 | 0 | 0 | 0 | 0 | 0 | pass |
| mean_all |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| var_all |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| std_all |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| norm | along a dim | 168 | 168 | 0 | 0 | 0 | 0 | 0 | pass |
| where_gt |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| where_scalar |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| clamp_mm |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| clamp_min |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| masked_fill_gt |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| sort | along a dim | 84 | 76 | 0 | 8 | 8 | 0 | 0 | pass |
| argsort | along a dim | 84 | 76 | 0 | 8 | 8 | 0 | 0 | pass |
| topk | along a dim | 112 | 88 | 0 | 24 | 24 | 0 | 0 | pass |
| argmax | along a dim | 84 | 72 | 0 | 12 | 8 | 4 | 0 | pass |
| argmin | along a dim | 84 | 72 | 0 | 12 | 8 | 4 | 0 | pass |
| argmax_all |  | 28 | 24 | 0 | 4 | 4 | 0 | 0 | pass |
| argmin_all |  | 28 | 24 | 0 | 4 | 4 | 0 | 0 | pass |
| prod | along a dim | 126 | 113 | 1 | 12 | 6 | 6 | 0 | pass |
| prod_all |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| sum_all |  | 49 | 47 | 2 | 0 | 0 | 0 | 0 | pass |
| median_all |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| median | along a dim | 84 | 72 | 0 | 12 | 12 | 0 | 0 | pass |
| nanmedian_all |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| quantile_q |  | 70 | 60 | 0 | 10 | 10 | 0 | 0 | pass |
| softmax | along a dim | 42 | 38 | 0 | 4 | 2 | 2 | 0 | pass |
| log_softmax | along a dim | 42 | 38 | 0 | 4 | 2 | 2 | 0 | pass |
| logsumexp | along a dim | 42 | 38 | 0 | 4 | 4 | 0 | 0 | pass |
| flip | along a dim | 147 | 133 | 0 | 14 | 14 | 0 | 0 | pass |
| roll | along a dim | 252 | 216 | 0 | 36 | 36 | 0 | 0 | pass |
| tril_d |  | 84 | 60 | 0 | 24 | 24 | 0 | 0 | pass |
| triu_d |  | 84 | 60 | 0 | 24 | 24 | 0 | 0 | pass |
| cummax | along a dim | 84 | 76 | 4 | 4 | 4 | 0 | 0 | pass |
| cummin | along a dim | 84 | 76 | 4 | 4 | 4 | 0 | 0 | pass |
| logcumsumexp | along a dim | 42 | 38 | 0 | 4 | 4 | 0 | 0 | pass |
| diff | along a dim | 112 | 96 | 0 | 16 | 16 | 0 | 0 | pass |
| count_nonzero | along a dim | 105 | 95 | 0 | 10 | 10 | 0 | 0 | pass |
| nansum | along a dim | 42 | 37 | 1 | 4 | 2 | 2 | 0 | pass |
| nanmean | along a dim | 42 | 37 | 1 | 4 | 2 | 2 | 0 | pass |
| kthvalue | along a dim | 112 | 88 | 0 | 24 | 24 | 0 | 0 | pass |
| mode | along a dim | 84 | 72 | 0 | 12 | 12 | 0 | 0 | pass |
| unique_all |  | 35 | 33 | 2 | 0 | 0 | 0 | 0 | pass |
| trace_all |  | 28 | 12 | 0 | 16 | 8 | 8 | 0 | pass |
| diag_d |  | 84 | 48 | 0 | 36 | 36 | 0 | 0 | pass |
| matmul |  | 60 | 60 | 0 | 0 | 0 | 0 | 0 | pass |
| dot |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| outer |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| tensordot |  | 4 | 2 | 0 | 2 | 2 | 0 | 0 | pass |
| cross | along a dim | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| kron |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fft_n |  | 252 | 252 | 0 | 0 | 0 | 0 | 0 | pass |
| ifft_n |  | 112 | 112 | 0 | 0 | 0 | 0 | 0 | pass |
| rfft_n |  | 84 | 84 | 0 | 0 | 0 | 0 | 0 | pass |
| irfft_n |  | 84 | 80 | 0 | 4 | 4 | 0 | 0 | pass |
| transpose_d |  | 147 | 119 | 0 | 28 | 28 | 0 | 0 | pass |
| permute |  | 21 | 21 | 0 | 0 | 0 | 0 | 0 | pass |
| flatten |  | 49 | 49 | 0 | 0 | 0 | 0 | 0 | pass |
| squeeze |  | 21 | 21 | 0 | 0 | 0 | 0 | 0 | pass |
| unsqueeze_d |  | 147 | 140 | 0 | 7 | 7 | 0 | 0 | pass |
| select_d |  | 294 | 217 | 0 | 77 | 77 | 0 | 0 | pass |
| repeat |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| index_select_d |  | 42 | 42 | 0 | 0 | 0 | 0 | 0 | pass |
| take |  | 21 | 21 | 0 | 0 | 0 | 0 | 0 | pass |
| gather_d |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| addcmul |  | 48 | 40 | 8 | 0 | 0 | 0 | 0 | pass |
| addcdiv |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| addmm |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| addmv |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| addr |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| bmm |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| baddbmm |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| addbmm |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| lerp_w |  | 72 | 72 | 0 | 0 | 0 | 0 | 0 | pass |
| nan_to_num |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| logit_eps |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| celu_a |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| leaky_relu_a |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| threshold |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| hardshrink_l |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| clamp_max |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| diag_embed_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| diagflat_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| diagonal_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| dist_p |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| ediff1d |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| fliplr |  | 10 | 10 | 0 | 0 | 0 | 0 | 0 | pass |
| flipud |  | 10 | 10 | 0 | 0 | 0 | 0 | 0 | pass |
| inner |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| isclose |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| ldexp |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| moveaxis |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| swapaxes |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| t |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| ravel |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| narrow_copy |  | 56 | 40 | 0 | 16 | 16 | 0 | 0 | pass |
| nonzero |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| masked_select_gt |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| polygamma_n |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| renorm |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| repeat_interleave |  | 56 | 48 | 0 | 8 | 8 | 0 | 0 | pass |
| rot90_k |  | 40 | 40 | 0 | 0 | 0 | 0 | 0 | pass |
| take_along_dim |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| unfold |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| zeta |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| bincount |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| cov_c |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| corrcoef |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| nanquantile_q |  | 56 | 44 | 4 | 8 | 8 | 0 | 0 | pass |
| index_add_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| index_fill_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| index_copy_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| select_scatter_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| slice_scatter_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| erfcinv |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| mvlgamma_p |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| broadcast_to |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| max | along a dim | 84 | 72 | 0 | 12 | 8 | 4 | 0 | pass |
| min | along a dim | 84 | 72 | 0 | 12 | 8 | 4 | 0 | pass |
| max_all |  | 28 | 24 | 0 | 4 | 4 | 0 | 0 | pass |
| min_all |  | 28 | 24 | 0 | 4 | 4 | 0 | 0 | pass |
| bitwise_left_shift |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| is_prime |  | 1 | 1 | 0 | 0 | 0 | 0 | 0 | pass |
| beta |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| abs2 |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| adjoint |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| airy |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| besseli_o |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| besselj_o |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| besselk_o |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| bessely_o |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| betaln |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| betaln_d |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_right_shift |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| block |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| cartprod |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| cartprod_3 |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| conj_physical |  | 36 | 36 | 0 | 0 | 0 | 0 | 0 | pass |
| dct_d |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| idct_d |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| dst_d |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| idst_d |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| diagonal_scatter_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| elu_a |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| equal |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| allclose |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| expand |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| expand_as |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| factorial |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fftshift |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| ifftshift |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| fftshift_dims |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| ifftshift_dims |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| frexp |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| ger |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| histc |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| histogram |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| layer_norm |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| mT |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| masked_scatter |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| max_pair_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| min_pair_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| aminmax_all |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| aminmax_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| sort_pair_d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| topk_pair_d |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| movedim |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| swapdims |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| nanstd_all |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| nanvar_all |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| nanvar_d |  | 24 | 12 | 12 | 0 | 0 | 0 | 0 | pass |
| nanstd_d |  | 24 | 12 | 12 | 0 | 0 | 0 | 0 | pass |
| prelu_w |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| prelu_t |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| reshape |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_add_d |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_reduce_d |  | 40 | 40 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_reduce_sum_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_reduce_amax_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_reduce_amin_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| index_reduce_d |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| sum_to_size |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| unflatten |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| unbind_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| chunk_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| split_d |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| split_sizes_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| tensor_split_n |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| hsplit_n |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| vsplit_n |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| dsplit_n |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| pile_d |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| unite_d |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| tril_inplace |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| triu_inplace |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| where_inplace |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| zero_inplace |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| fill_inplace |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| fill_diagonal_inplace |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| logical_not_inplace |  | 35 | 35 | 0 | 0 | 0 | 0 | 0 | pass |
| put_inplace |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| masked_scatter_inplace |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_inplace |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_add_inplace |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| scatter_reduce_inplace |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| abs2_inplace |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| conj_physical_inplace |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| bitwise_right_shift_inplace |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| elu_inplace |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| swapdims_inplace |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| index_reduce_inplace |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| kurtosis_all |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| kurtosis_d |  | 24 | 22 | 0 | 2 | 2 | 0 | 0 | pass |
| skewness_all |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| skewness_d |  | 24 | 22 | 0 | 2 | 2 | 0 | 0 | pass |
| center_all |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| center_d |  | 24 | 22 | 0 | 2 | 2 | 0 | 0 | pass |
| standardize_all |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| standardize_d |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| count |  | 20 | 12 | 8 | 0 | 0 | 0 | 0 | pass |
| comp |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| setdiff1d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| intersect1d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| union1d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| setxor1d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| comp_s_u |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| intersection_n |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| unionize_n |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| isin |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| intersection_along_d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| setdiff_along_d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| setxor_along_d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| unionize_along_d |  | 32 | 32 | 0 | 0 | 0 | 0 | 0 | pass |
| cplxpair |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| hilbert_d |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| unwrap_d |  | 48 | 48 | 0 | 0 | 0 | 0 | 0 | pass |
| stft |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| istft |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_sum |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_count |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_mean |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_var |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_std |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_min |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_max |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_median |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| grouped_mode |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| extract_m |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| index_m |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| extract_put_m |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| slice |  | 64 | 64 | 0 | 0 | 0 | 0 | 0 | pass |
| pos_1 |  | 15 | 15 | 0 | 0 | 0 | 0 | 0 | pass |
| pos_2 |  | 30 | 30 | 0 | 0 | 0 | 0 | 0 | pass |
| pos_3 |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| index_put |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| index_put_inplace |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| factor |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| prime |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| invalid |  | 35 | 35 | 0 | 0 | 0 | 0 | 0 | pass |
| invalid_index |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| op_not |  | 21 | 21 | 0 | 0 | 0 | 0 | 0 | pass |
| op_and |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| op_or |  | 27 | 27 | 0 | 0 | 0 | 0 | 0 | pass |
| op_and_inplace |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| op_or_inplace |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| threshold_inplace |  | 14 | 14 | 0 | 0 | 0 | 0 | 0 | pass |
| traverse_slice_m |  | 20 | 20 | 0 | 0 | 0 | 0 | 0 | pass |
| traverse_put_m |  | 20 | 20 | 0 | 0 | 0 | 0 | 0 | pass |
| traverse_put_inplace |  | 20 | 20 | 0 | 0 | 0 | 0 | 0 | pass |
| extract_put_inplace |  | 24 | 24 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_bernoulli_p |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_bernoulli_t |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_bernoulli_pm |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_cauchy |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_exponential |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_geometric |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_log_normal |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_normal |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_random |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_uniform |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_rrelu |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_rrelu_eval |  | 28 | 28 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_multinomial |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_multinomial_wo |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_rand |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_randn |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_rand_btw |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_rand_like |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_randn_like |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_normal |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_randint |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_randint_like |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_randperm |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_bernoulli |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_poisson |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| rnd_f_multinomial |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_arange |  | 15 | 12 | 0 | 3 | 0 | 3 | 0 | pass |
| fac_linspace |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_logspace |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_eye |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_eye_like |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_full |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_full_like |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_ones |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_ones_like |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_zeros |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_zeros_like |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_empty |  | 3 | 3 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_empty_like |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_inf |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_nan |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_complex |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_polar |  | 4 | 4 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_where |  | 16 | 16 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_branch |  | 6 | 6 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_einsum |  | 44 | 44 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_pile |  | 12 | 12 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_unite |  | 8 | 8 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_make |  | 3 | 3 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_undefined |  | 1 | 1 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_print |  | 2 | 2 | 0 | 0 | 0 | 0 | 0 | pass |
| fac_from_host |  | 1 | 1 | 0 | 0 | 0 | 0 | 0 | pass |

## Checklist of the documented surface

| Kind | Method | Status | Basis |
|---|---|---|---|
| method | abs | pass | differential vs torch |
| method | abs2 | pass | differential vs torch |
| method | acos | pass | differential vs torch |
| method | acosh | pass | differential vs torch |
| method | add | pass | differential vs torch |
| method | addbmm | pass | differential vs torch |
| method | addcdiv | pass | differential vs torch |
| method | addcmul | pass | differential vs torch |
| method | addmm | pass | differential vs torch |
| method | addmv | pass | differential vs torch |
| method | addr | pass | differential vs torch |
| method | adjoint | pass | differential vs torch |
| method | airy | pass | differential vs torch |
| method | all | pass | differential vs torch |
| method | allclose | pass | differential vs torch |
| method | amax | pass | differential vs torch |
| method | amin | pass | differential vs torch |
| method | aminmax | pass | differential vs torch |
| method | angle | pass | differential vs torch |
| method | antidiff | n/a | accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above) |
| method | any | pass | differential vs torch |
| method | argmax | pass | differential vs torch |
| method | argmin | pass | differential vs torch |
| method | argsort | pass | differential vs torch |
| method | as_strided | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | asin | pass | differential vs torch |
| method | asinh | pass | differential vs torch |
| method | atan | pass | differential vs torch |
| method | atan2 | pass | differential vs torch |
| method | atanh | pass | differential vs torch |
| method | baddbmm | pass | differential vs torch |
| method | bernoulli | pass | differential vs torch |
| method | bernoulli_ | pass | differential vs torch |
| method | besseli | pass | differential vs torch |
| method | besselj | pass | differential vs torch |
| method | besselk | pass | differential vs torch |
| method | bessely | pass | differential vs torch |
| method | beta | pass | differential vs torch |
| method | betaln | pass | differential vs torch |
| method | bincount | pass | differential vs torch |
| method | bitwise_and | pass | differential vs torch |
| method | bitwise_left_shift | pass | differential vs torch |
| method | bitwise_not | pass | differential vs torch |
| method | bitwise_or | pass | differential vs torch |
| method | bitwise_right_shift | pass | differential vs torch |
| method | bitwise_xor | pass | differential vs torch |
| method | block | pass | differential vs torch |
| method | bmm | pass | differential vs torch |
| method | broadcast_to | pass | differential vs torch |
| method | calc | n/a | accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above) |
| method | cartprod | pass | differential vs torch |
| method | cauchy_ | pass | differential vs torch |
| method | cbrt | pass | differential vs torch |
| method | ceil | pass | differential vs torch |
| method | celu | pass | differential vs torch |
| method | center | pass | differential vs torch |
| method | chunk | pass | differential vs torch |
| method | clamp | pass | differential vs torch |
| method | clamp_max | pass | differential vs torch |
| method | clamp_min | pass | differential vs torch |
| method | clear | n/a | releases storage; no numerical result |
| method | clone | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | comp | pass | differential vs torch |
| method | conj | pass | differential vs torch |
| method | conj_physical | pass | differential vs torch |
| method | contiguous | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | copy_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | copysign | pass | differential vs torch |
| method | corrcoef | pass | differential vs torch |
| method | cos | pass | differential vs torch |
| method | cosh | pass | differential vs torch |
| method | count | pass | differential vs torch |
| method | count_nonzero | pass | differential vs torch |
| method | cov | pass | differential vs torch |
| method | cplxpair | pass | differential vs torch |
| method | cross | pass | differential vs torch |
| method | cummax | pass | differential vs torch |
| method | cummin | pass | differential vs torch |
| method | cumprod | pass | differential vs torch |
| method | cumsum | pass | differential vs torch |
| method | dct | pass | differential vs torch |
| method | deg2rad | pass | differential vs torch |
| method | detach | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | detach_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | diag | pass | differential vs torch |
| method | diag_embed | pass | differential vs torch |
| method | diagflat | pass | differential vs torch |
| method | diagonal | pass | differential vs torch |
| method | diagonal_scatter | pass | differential vs torch |
| method | diff | pass | differential vs torch |
| method | digamma | pass | differential vs torch |
| method | dim | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | dist | pass | differential vs torch |
| method | div | pass | differential vs torch |
| method | dsplit | pass | differential vs torch |
| method | dst | pass | differential vs torch |
| method | dtype | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | ediff1d | pass | differential vs torch |
| method | elu | pass | differential vs torch |
| method | eq | pass | differential vs torch |
| method | equal | pass | differential vs torch |
| method | erf | pass | differential vs torch |
| method | erfc | pass | differential vs torch |
| method | erfcinv | pass | differential vs torch |
| method | erfinv | pass | differential vs torch |
| method | exp | pass | differential vs torch |
| method | exp2 | pass | differential vs torch |
| method | expand | pass | differential vs torch |
| method | expand_as | pass | differential vs torch |
| method | expm1 | pass | differential vs torch |
| method | exponential_ | pass | differential vs torch |
| method | extract | pass | differential vs torch |
| method | extract_put | pass | differential vs torch |
| method | extract_put_ | pass | differential vs torch |
| method | factor | pass | differential vs torch |
| method | factorial | pass | differential vs torch |
| method | fft | pass | differential vs torch |
| method | fftshift | pass | differential vs torch |
| method | fill | pass | differential vs torch |
| method | fill_diagonal | pass | differential vs torch |
| method | flatten | pass | differential vs torch |
| method | flip | pass | differential vs torch |
| method | fliplr | pass | differential vs torch |
| method | flipud | pass | differential vs torch |
| method | float_power | pass | differential vs torch |
| method | floor | pass | differential vs torch |
| method | floor_divide | pass | differential vs torch |
| method | fmax | pass | differential vs torch |
| method | fmin | pass | differential vs torch |
| method | fmod | pass | differential vs torch |
| method | frac | pass | differential vs torch |
| method | frexp | pass | differential vs torch |
| method | gather | pass | differential vs torch |
| method | gcd | pass | differential vs torch |
| method | ge | pass | differential vs torch |
| method | gelu | pass | differential vs torch |
| method | geometric_ | pass | differential vs torch |
| method | ger | pass | differential vs torch |
| method | grouped_count | pass | differential vs torch |
| method | grouped_max | pass | differential vs torch |
| method | grouped_mean | pass | differential vs torch |
| method | grouped_median | pass | differential vs torch |
| method | grouped_min | pass | differential vs torch |
| method | grouped_mode | pass | differential vs torch |
| method | grouped_std | pass | differential vs torch |
| method | grouped_sum | pass | differential vs torch |
| method | grouped_var | pass | differential vs torch |
| method | gt | pass | differential vs torch |
| method | hardshrink | pass | differential vs torch |
| method | hardsigmoid | pass | differential vs torch |
| method | hardswish | pass | differential vs torch |
| method | has_sensitivity | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | heaviside | pass | differential vs torch |
| method | hilbert | pass | differential vs torch |
| method | histc | pass | differential vs torch |
| method | histogram | pass | differential vs torch |
| method | host | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | hsplit | pass | differential vs torch |
| method | hypot | pass | differential vs torch |
| method | i0 | pass | differential vs torch |
| method | idct | pass | differential vs torch |
| method | idst | pass | differential vs torch |
| method | ifft | pass | differential vs torch |
| method | ifftshift | pass | differential vs torch |
| method | igamma | pass | differential vs torch |
| method | igammac | pass | differential vs torch |
| method | imag | pass | differential vs torch |
| method | index | pass | differential vs torch |
| method | index_add | pass | differential vs torch |
| method | index_copy | pass | differential vs torch |
| method | index_fill | pass | differential vs torch |
| method | index_put | pass | differential vs torch |
| method | index_put_ | pass | differential vs torch |
| method | index_reduce | pass | differential vs torch |
| method | index_select | pass | differential vs torch |
| method | inner | pass | differential vs torch |
| method | intersect1d | pass | differential vs torch |
| method | intersection | pass | differential vs torch |
| method | intersection_along | pass | differential vs torch |
| method | invalid | pass | differential vs torch |
| method | invalid_index | pass | differential vs torch |
| method | irfft | pass | differential vs torch |
| method | is_complex | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_contiguous | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_cpu | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_cuda | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_floating_point | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_gpu | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_leaf | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_mps | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_nonzero | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_prime | pass | differential vs torch |
| method | is_same_size | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_set_to | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | is_signed | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | isclose | pass | differential vs torch |
| method | isfinite | pass | differential vs torch |
| method | isin | pass | differential vs torch |
| method | isinf | pass | differential vs torch |
| method | isnan | pass | differential vs torch |
| method | isneginf | pass | differential vs torch |
| method | isposinf | pass | differential vs torch |
| method | isreal | pass | differential vs torch |
| method | istft | pass | differential vs torch |
| method | item | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | items | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | kron | pass | differential vs torch |
| method | kthvalue | pass | differential vs torch |
| method | kurtosis | pass | differential vs torch |
| method | layer_norm | pass | differential vs torch |
| method | lcm | pass | differential vs torch |
| method | ldexp | pass | differential vs torch |
| method | le | pass | differential vs torch |
| method | leaky_relu | pass | differential vs torch |
| method | lerp | pass | differential vs torch |
| method | lgamma | pass | differential vs torch |
| method | linearalg | n/a | accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above) |
| method | log | pass | differential vs torch |
| method | log10 | pass | differential vs torch |
| method | log1p | pass | differential vs torch |
| method | log2 | pass | differential vs torch |
| method | log_normal_ | pass | differential vs torch |
| method | log_softmax | pass | differential vs torch |
| method | logaddexp | pass | differential vs torch |
| method | logaddexp2 | pass | differential vs torch |
| method | logcumsumexp | pass | differential vs torch |
| method | logical_and | pass | differential vs torch |
| method | logical_not | pass | differential vs torch |
| method | logical_not_ | pass | differential vs torch |
| method | logical_or | pass | differential vs torch |
| method | logical_xor | pass | differential vs torch |
| method | logit | pass | differential vs torch |
| method | logsumexp | pass | differential vs torch |
| method | lt | pass | differential vs torch |
| method | mT | pass | differential vs torch |
| method | masked_fill | pass | differential vs torch |
| method | masked_scatter | pass | differential vs torch |
| method | masked_scatter_ | pass | differential vs torch |
| method | masked_select | pass | differential vs torch |
| method | max | pass | differential vs torch |
| method | max_pair | pass | differential vs torch |
| method | maximum | pass | differential vs torch |
| method | mean | pass | differential vs torch |
| method | median | pass | differential vs torch |
| method | min | pass | differential vs torch |
| method | min_pair | pass | differential vs torch |
| method | minimum | pass | differential vs torch |
| method | mish | pass | differential vs torch |
| method | mode | pass | differential vs torch |
| method | moveaxis | pass | differential vs torch |
| method | movedim | pass | differential vs torch |
| method | mul | pass | differential vs torch |
| method | multinomial | pass | differential vs torch |
| method | mvlgamma | pass | differential vs torch |
| method | nan_to_num | pass | differential vs torch |
| method | nanmean | pass | differential vs torch |
| method | nanmedian | pass | differential vs torch |
| method | nanquantile | pass | differential vs torch |
| method | nanstd | pass | differential vs torch |
| method | nansum | pass | differential vs torch |
| method | nanvar | pass | differential vs torch |
| method | narrow_copy | pass | differential vs torch |
| method | ne | pass | differential vs torch |
| method | neg | pass | differential vs torch |
| method | nextafter | pass | differential vs torch |
| method | no_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | nonzero | pass | differential vs torch |
| method | norm | pass | differential vs torch |
| method | normal_ | pass | differential vs torch |
| method | numel | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | operators | pass | differential vs torch |
| method | outer | pass | differential vs torch |
| method | permute | pass | differential vs torch |
| method | pile | pass | differential vs torch |
| method | platform | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | polygamma | pass | differential vs torch |
| method | pos | pass | differential vs torch |
| method | positive | pass | differential vs torch |
| method | pow | pass | differential vs torch |
| method | prelu | pass | differential vs torch |
| method | prime | pass | differential vs torch |
| method | prod | pass | differential vs torch |
| method | put_ | pass | differential vs torch |
| method | quantile | pass | differential vs torch |
| method | rad2deg | pass | differential vs torch |
| method | random_ | pass | differential vs torch |
| method | ravel | pass | differential vs torch |
| method | real | pass | differential vs torch |
| method | reciprocal | pass | differential vs torch |
| method | relu | pass | differential vs torch |
| method | remainder | pass | differential vs torch |
| method | rename | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | renorm | pass | differential vs torch |
| method | repeat | pass | differential vs torch |
| method | repeat_interleave | pass | differential vs torch |
| method | reshape | pass | differential vs torch |
| method | resize | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | resize_as | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | retain_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | retains_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | reverse | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | rfft | pass | differential vs torch |
| method | roll | pass | differential vs torch |
| method | rot90 | pass | differential vs torch |
| method | round | pass | differential vs torch |
| method | rrelu | pass | differential vs torch |
| method | rsqrt | pass | differential vs torch |
| method | scatter | pass | differential vs torch |
| method | scatter_ | pass | differential vs torch |
| method | scatter_add | pass | differential vs torch |
| method | scatter_add_ | pass | differential vs torch |
| method | scatter_reduce | pass | differential vs torch |
| method | scatter_reduce_ | pass | differential vs torch |
| method | scatter_reduce_amax | pass | differential vs torch |
| method | scatter_reduce_amin | pass | differential vs torch |
| method | scatter_reduce_sum | pass | differential vs torch |
| method | select | pass | differential vs torch |
| method | select_scatter | pass | differential vs torch |
| method | selu | pass | differential vs torch |
| method | sensitivity | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | set | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | setdiff1d | pass | differential vs torch |
| method | setdiff_along | pass | differential vs torch |
| method | setxor1d | pass | differential vs torch |
| method | setxor_along | pass | differential vs torch |
| method | sgn | pass | differential vs torch |
| method | sigmoid | pass | differential vs torch |
| method | sign | pass | differential vs torch |
| method | signbit | pass | differential vs torch |
| method | silu | pass | differential vs torch |
| method | sin | pass | differential vs torch |
| method | sinc | pass | differential vs torch |
| method | sinh | pass | differential vs torch |
| method | size | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | sizes | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | skewness | pass | differential vs torch |
| method | slice | pass | differential vs torch |
| method | slice_scatter | pass | differential vs torch |
| method | softmax | pass | differential vs torch |
| method | softplus | pass | differential vs torch |
| method | sort | pass | differential vs torch |
| method | sort_pair | pass | differential vs torch |
| method | sparse_resize | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | split | pass | differential vs torch |
| method | split_with_sizes | pass | differential vs torch |
| method | sqrt | pass | differential vs torch |
| method | square | pass | differential vs torch |
| method | squeeze | pass | differential vs torch |
| method | standardize | pass | differential vs torch |
| method | stat | n/a | accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above) |
| method | std | pass | differential vs torch |
| method | stft | pass | differential vs torch |
| method | storage_version | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | stride | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | strides | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | sub | pass | differential vs torch |
| method | sum | pass | differential vs torch |
| method | sum_to_size | pass | differential vs torch |
| method | swapaxes | pass | differential vs torch |
| method | swapdims | pass | differential vs torch |
| method | t | pass | differential vs torch |
| method | take | pass | differential vs torch |
| method | take_along_dim | pass | differential vs torch |
| method | tan | pass | differential vs torch |
| method | tanh | pass | differential vs torch |
| method | tensor | unverified | needs LibTorch headers; the bridge is header-only, its round-trip test (test_torch_bridge_roundtrip.cpp) is not built by this tree, and it was not run |
| method | tensor_split | pass | differential vs torch |
| method | tensordot | pass | differential vs torch |
| method | threshold | pass | differential vs torch |
| method | threshold_ | pass | differential vs torch |
| method | to | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | topk | pass | differential vs torch |
| method | topk_pair | pass | differential vs torch |
| method | trace | pass | differential vs torch |
| method | tracks_slope | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | tracks_slope_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | transpose | pass | differential vs torch |
| method | traverse | n/a | accessor entry point; its member methods are listed under the accessor's own reference (the stat members used here are checked above) |
| method | traverse_put | pass | differential vs torch |
| method | traverse_put_ | pass | differential vs torch |
| method | traverse_slice | pass | differential vs torch |
| method | tril | pass | differential vs torch |
| method | tril_ | pass | differential vs torch |
| method | triu | pass | differential vs torch |
| method | triu_ | pass | differential vs torch |
| method | trunc | pass | differential vs torch |
| method | unbind | pass | differential vs torch |
| method | unflatten | pass | differential vs torch |
| method | unfold | pass | differential vs torch |
| method | uniform_ | pass | differential vs torch |
| method | union1d | pass | differential vs torch |
| method | unionize | pass | differential vs torch |
| method | unionize_along | pass | differential vs torch |
| method | unique | pass | differential vs torch |
| method | unite | pass | differential vs torch |
| method | unsqueeze | pass | differential vs torch |
| method | unwrap | pass | differential vs torch |
| method | var | pass | differential vs torch |
| method | view | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | vsplit | pass | differential vs torch |
| method | where | pass | differential vs torch |
| method | where_ | pass | differential vs torch |
| method | xlogy | pass | differential vs torch |
| method | zero | pass | differential vs torch |
| method | zeta | pass | differential vs torch |
| factory | arange | pass | differential vs torch |
| factory | bernoulli | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | branch | pass | differential vs torch |
| factory | complex | pass | differential vs torch |
| factory | einsum | pass | differential vs torch |
| factory | empty | pass | differential vs torch |
| factory | empty_like | pass | differential vs torch |
| factory | eye | pass | differential vs torch |
| factory | eye_like | pass | differential vs torch |
| factory | from_host | pass | checked against constructed expectation |
| factory | from_torch | unverified | needs LibTorch headers; the bridge is header-only, its round-trip test (test_torch_bridge_roundtrip.cpp) is not built by this tree, and it was not run |
| factory | full | pass | differential vs torch |
| factory | full_like | pass | differential vs torch |
| factory | inf | pass | differential vs torch |
| factory | linspace | pass | differential vs torch |
| factory | logspace | pass | differential vs torch |
| factory | make | pass | differential vs torch |
| factory | multinomial | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | nan | pass | differential vs torch |
| factory | normal | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | ones | pass | differential vs torch |
| factory | ones_like | pass | differential vs torch |
| factory | pile | pass | differential vs torch |
| factory | poisson | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | polar | pass | differential vs torch |
| factory | print | pass | checked against constructed expectation |
| factory | rand | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | rand_btw | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | rand_like | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | randint | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | randint_like | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | randn | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | randn_like | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | randperm | pass | distribution test (Kolmogorov-Smirnov or chi-square) |
| factory | undefined | pass | checked against constructed expectation |
| factory | unite | pass | differential vs torch |
| factory | where | pass | differential vs torch |
| factory | zeros | pass | differential vs torch |
| factory | zeros_like | pass | differential vs torch |

Totals: n/a 51, pass 391, unverified 2 (of 444 pages)
