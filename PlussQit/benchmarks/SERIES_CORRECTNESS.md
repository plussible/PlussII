# Series correctness against torch

Differential check of `pluss::Series` against torch (ATen semantics are the reference; where torch and numpy disagree Series follows torch).
Identical inputs (generated once in numpy) go to both; result dtype, shape and values are compared with tolerances scaled to the dtype.
Inputs per method and dtype (float32, float64, int32/int64, bool, complex where supported): random normal values, an edge set
(NaN, +-inf, +-0, 1e+-30, negatives into sqrt/log/pow), empty, single element, 0-d, broadcasting, transposed and stride-2 views;
reductions and scans also run every dim (0, 1, -1) with keepdim on and off, var/std both ddof values, and the ordering ops use a stable reference.

**Status: in progress.** 249 harness entries (about 11 500 cases) cover unary, binary, scalar-operand, reduction, scan, ordering, selection,
linear-algebra, transform, shape, index and fused ops; none has an unexplained mismatch. The checklist at the end lists every documented
page and whether it is covered; pages marked pending are not claimed as checked. Totals: n/a 45, pass 220, pending 179 (of 444 pages)

Reproduce:

```bash
export PATH=<cpp_env prefix>/bin:$PATH
tools/build_benchmark.sh PlussQit/benchmarks/diff/series_diff.cpp build_cpp_env/bench/series_diff
python3 PlussQit/benchmarks/diff/series_diff.py build_cpp_env/bench/series_diff --out report.md
python3 PlussQit/benchmarks/diff/checklist.py report.md PlussQit/docs/sphinx/api > checklist.md
```

"Series cases" counts every generated case; "matches torch" counts the cases whose dtype, shape and values agree. Cases that torch itself
rejects (for example `mean` of an integer tensor) are the difference when Mismatches is 0. Status `open` would list a method with an
unexplained mismatch; known torch quirks and documented Series choices are counted as matching and named in the Note column (the list
with reasons is `EXPECTED` in `series_diff.py`).

Documented choices (compared by value only): integer true-division returns float64; `bool + bool` is arithmetic (int64);
an integer-valued C++ double scalar keeps an integer tensor's dtype; `heaviside(NaN)` is NaN; `unique` merges NaNs (numpy), torch keeps each.

## Per-method results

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
| where_gt | 36 | 36 | 0 | pass |  |
| where_scalar | 28 | 28 | 0 | pass |  |
| clamp_mm | 42 | 42 | 0 | pass |  |
| clamp_min_s | 28 | 28 | 0 | pass |  |
| masked_fill_gt | 28 | 28 | 0 | pass |  |
| sort_dim | 84 | 76 | 0 | pass |  |
| argsort_dim | 84 | 76 | 0 | pass |  |
| topk_dim | 112 | 88 | 0 | pass |  |
| argmax_dim | 84 | 72 | 0 | pass |  |
| argmin_dim | 84 | 72 | 0 | pass |  |
| argmax_all | 28 | 24 | 0 | pass |  |
| argmin_all | 28 | 24 | 0 | pass |  |
| prod_dim | 126 | 114 | 0 | pass | (1 expected torch-quirk cases) |
| prod_all | 28 | 28 | 0 | pass |  |
| sum_all | 49 | 49 | 0 | pass | (2 expected torch-quirk cases) |
| median_all | 28 | 28 | 0 | pass |  |
| median_dim | 84 | 72 | 0 | pass |  |
| nanmedian_all | 14 | 14 | 0 | pass |  |
| quantile_q | 70 | 60 | 0 | pass |  |
| softmax_dim | 42 | 38 | 0 | pass |  |
| log_softmax_dim | 42 | 38 | 0 | pass |  |
| logsumexp_dim | 42 | 38 | 0 | pass |  |
| flip_dim | 147 | 133 | 0 | pass |  |
| roll_dim | 252 | 216 | 0 | pass |  |
| tril_d | 84 | 60 | 0 | pass |  |
| triu_d | 84 | 60 | 0 | pass |  |
| cummax_dim | 84 | 80 | 0 | pass | (4 expected torch-quirk cases) |
| cummin_dim | 84 | 80 | 0 | pass | (4 expected torch-quirk cases) |
| logcumsumexp_dim | 42 | 38 | 0 | pass |  |
| diff_dim | 112 | 96 | 0 | pass |  |
| count_nonzero_dim | 105 | 95 | 0 | pass |  |
| nansum_dim | 42 | 38 | 0 | pass | (1 expected torch-quirk cases) |
| nanmean_dim | 42 | 38 | 0 | pass | (1 expected torch-quirk cases) |
| kthvalue_dim | 112 | 88 | 0 | pass |  |
| mode_dim | 84 | 72 | 0 | pass |  |
| unique_all | 35 | 35 | 0 | pass | (2 expected torch-quirk cases) |
| trace_all | 28 | 12 | 0 | pass |  |
| diag_d | 84 | 48 | 0 | pass |  |
| matmul_s | 60 | 60 | 0 | pass |  |
| dot_s | 12 | 12 | 0 | pass |  |
| outer_s | 8 | 8 | 0 | pass |  |
| tensordot_s | 4 | 2 | 0 | pass |  |
| cross_dim | 4 | 4 | 0 | pass |  |
| kron_s | 4 | 4 | 0 | pass |  |
| fft_n | 252 | 252 | 0 | pass |  |
| ifft_n | 112 | 112 | 0 | pass |  |
| rfft_n | 84 | 84 | 0 | pass |  |
| irfft_n | 84 | 80 | 0 | pass |  |
| transpose_d | 147 | 119 | 0 | pass |  |
| permute_s | 21 | 21 | 0 | pass |  |
| flatten_s | 49 | 49 | 0 | pass |  |
| squeeze_s | 21 | 21 | 0 | pass |  |
| unsqueeze_d | 147 | 140 | 0 | pass |  |
| select_d | 294 | 217 | 0 | pass |  |
| repeat_s | 28 | 28 | 0 | pass |  |
| index_select_d | 42 | 42 | 0 | pass |  |
| take_s | 21 | 21 | 0 | pass |  |
| gather_d | 14 | 14 | 0 | pass |  |
| addcmul_s | 48 | 48 | 0 | pass | (8 expected torch-quirk cases) |
| addcdiv_s | 24 | 24 | 0 | pass |  |
| addmm_s | 12 | 12 | 0 | pass |  |
| addmv_s | 6 | 6 | 0 | pass |  |
| addr_s | 6 | 6 | 0 | pass |  |
| bmm_s | 8 | 8 | 0 | pass |  |
| baddbmm_s | 6 | 6 | 0 | pass |  |
| addbmm_s | 6 | 6 | 0 | pass |  |
| lerp_w | 72 | 72 | 0 | pass |  |
| nan_to_num_s | 14 | 14 | 0 | pass |  |
| logit_eps | 14 | 14 | 0 | pass |  |
| celu_a | 28 | 28 | 0 | pass |  |
| leaky_relu_a | 28 | 28 | 0 | pass |  |
| threshold_s | 14 | 14 | 0 | pass |  |
| hardshrink_l | 28 | 28 | 0 | pass |  |
| clamp_max_s | 14 | 14 | 0 | pass |  |
| diag_embed_d | 24 | 24 | 0 | pass |  |
| diagflat_d | 24 | 24 | 0 | pass |  |
| diagonal_d | 24 | 24 | 0 | pass |  |
| dist_p | 6 | 6 | 0 | pass |  |
| ediff1d_s | 28 | 28 | 0 | pass |  |
| fliplr_s | 10 | 10 | 0 | pass |  |
| flipud_s | 10 | 10 | 0 | pass |  |
| inner_s | 2 | 2 | 0 | pass |  |
| isclose_s | 36 | 36 | 0 | pass |  |
| ldexp_s | 2 | 2 | 0 | pass |  |
| moveaxis_s | 8 | 8 | 0 | pass |  |
| swapaxes_s | 8 | 8 | 0 | pass |  |
| t_s | 12 | 12 | 0 | pass |  |
| ravel_s | 28 | 28 | 0 | pass |  |
| narrow_copy_s | 56 | 40 | 0 | pass |  |
| nonzero_s | 28 | 28 | 0 | pass |  |
| masked_select_gt | 28 | 28 | 0 | pass |  |
| polygamma_n | 28 | 28 | 0 | pass |  |
| renorm_s | 4 | 4 | 0 | pass |  |
| repeat_interleave_s | 56 | 48 | 0 | pass |  |
| rot90_k | 40 | 40 | 0 | pass |  |
| take_along_dim_s | 4 | 4 | 0 | pass |  |
| unfold_s | 12 | 12 | 0 | pass |  |
| zeta_s | 2 | 2 | 0 | pass |  |
| bincount_s | 4 | 4 | 0 | pass |  |
| cov_c | 8 | 8 | 0 | pass |  |
| corrcoef_s | 2 | 2 | 0 | pass |  |
| nanquantile_q | 56 | 48 | 0 | pass | (4 expected torch-quirk cases) |
| index_add_d | 8 | 8 | 0 | pass |  |
| index_fill_d | 4 | 4 | 0 | pass |  |
| index_copy_d | 4 | 4 | 0 | pass |  |
| select_scatter_d | 4 | 4 | 0 | pass |  |
| slice_scatter_d | 4 | 4 | 0 | pass |  |
| erfcinv_s | 4 | 4 | 0 | pass |  |
| mvlgamma_p | 6 | 6 | 0 | pass |  |
| broadcast_to_s | 12 | 12 | 0 | pass |  |
| max_dim | 84 | 72 | 0 | pass |  |
| min_dim | 84 | 72 | 0 | pass |  |
| max_all | 28 | 24 | 0 | pass |  |
| min_all | 28 | 24 | 0 | pass |  |
| bitwise_left_shift_s | 2 | 2 | 0 | pass |  |
| is_prime_s | 1 | 0 | 0 | pass |  |
| beta_s | 2 | 2 | 0 | pass |  |

## Checklist of the documented surface

| Kind | Method | Status | Basis |
|---|---|---|---|
| method | abs | pass | differential vs torch |
| method | abs2 | pending | not yet in the harness |
| method | acos | pass | differential vs torch |
| method | acosh | pass | differential vs torch |
| method | add | pass | differential vs torch |
| method | addbmm | pass | differential vs torch |
| method | addcdiv | pass | differential vs torch |
| method | addcmul | pass | differential vs torch |
| method | addmm | pass | differential vs torch |
| method | addmv | pass | differential vs torch |
| method | addr | pass | differential vs torch |
| method | adjoint | pending | not yet in the harness |
| method | airy | pending | not yet in the harness |
| method | all | pass | differential vs torch |
| method | allclose | pending | not yet in the harness |
| method | amax | pass | differential vs torch |
| method | amin | pass | differential vs torch |
| method | aminmax | pending | not yet in the harness |
| method | angle | pass | differential vs torch |
| method | antidiff | pending | accessor over PlussMa: needs its own oracle |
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
| method | bernoulli | pending | random generator: needs a distribution test, not an element-wise diff |
| method | bernoulli_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | besseli | pending | not yet in the harness |
| method | besselj | pending | not yet in the harness |
| method | besselk | pending | not yet in the harness |
| method | bessely | pending | not yet in the harness |
| method | beta | pass | differential vs torch |
| method | betaln | pending | not yet in the harness |
| method | bincount | pass | differential vs torch |
| method | bitwise_and | pass | differential vs torch |
| method | bitwise_left_shift | pass | differential vs torch |
| method | bitwise_not | pass | differential vs torch |
| method | bitwise_or | pass | differential vs torch |
| method | bitwise_right_shift | pending | not yet in the harness |
| method | bitwise_xor | pass | differential vs torch |
| method | block | pending | not yet in the harness |
| method | bmm | pass | differential vs torch |
| method | broadcast_to | pass | differential vs torch |
| method | calc | pending | accessor over PlussMa: needs its own oracle |
| method | cartprod | pending | not yet in the harness |
| method | cauchy_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | cbrt | pass | differential vs torch |
| method | ceil | pass | differential vs torch |
| method | celu | pass | differential vs torch |
| method | center | pending | not yet in the harness |
| method | chunk | pending | not yet in the harness |
| method | clamp | pass | differential vs torch |
| method | clamp_max | pass | differential vs torch |
| method | clamp_min | pass | differential vs torch |
| method | clear | pending | not yet in the harness |
| method | clone | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | comp | pending | not yet in the harness |
| method | conj | pass | differential vs torch |
| method | conj_physical | pending | not yet in the harness |
| method | contiguous | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | copy_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | copysign | pass | differential vs torch |
| method | corrcoef | pass | differential vs torch |
| method | cos | pass | differential vs torch |
| method | cosh | pass | differential vs torch |
| method | count | pending | not yet in the harness |
| method | count_nonzero | pass | differential vs torch |
| method | cov | pass | differential vs torch |
| method | cplxpair | pending | not yet in the harness |
| method | cross | pass | differential vs torch |
| method | cummax | pass | differential vs torch |
| method | cummin | pass | differential vs torch |
| method | cumprod | pass | differential vs torch |
| method | cumsum | pass | differential vs torch |
| method | dct | pending | not yet in the harness |
| method | deg2rad | pass | differential vs torch |
| method | detach | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | detach_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | diag | pass | differential vs torch |
| method | diag_embed | pass | differential vs torch |
| method | diagflat | pass | differential vs torch |
| method | diagonal | pass | differential vs torch |
| method | diagonal_scatter | pending | not yet in the harness |
| method | diff | pass | differential vs torch |
| method | digamma | pass | differential vs torch |
| method | dim | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | dist | pass | differential vs torch |
| method | div | pass | differential vs torch |
| method | dsplit | pending | not yet in the harness |
| method | dst | pending | not yet in the harness |
| method | dtype | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | ediff1d | pass | differential vs torch |
| method | elu | pending | not yet in the harness |
| method | eq | pass | differential vs torch |
| method | equal | pending | not yet in the harness |
| method | erf | pass | differential vs torch |
| method | erfc | pass | differential vs torch |
| method | erfcinv | pass | differential vs torch |
| method | erfinv | pass | differential vs torch |
| method | exp | pass | differential vs torch |
| method | exp2 | pass | differential vs torch |
| method | expand | pending | not yet in the harness |
| method | expand_as | pending | not yet in the harness |
| method | expm1 | pass | differential vs torch |
| method | exponential_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | extract | pending | accessor over PlussMa: needs its own oracle |
| method | extract_put | pending | accessor over PlussMa: needs its own oracle |
| method | extract_put_ | pending | accessor over PlussMa: needs its own oracle |
| method | factor | pending | not yet in the harness |
| method | factorial | pending | not yet in the harness |
| method | fft | pass | differential vs torch |
| method | fftshift | pending | not yet in the harness |
| method | fill | pending | not yet in the harness |
| method | fill_diagonal | pending | not yet in the harness |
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
| method | frexp | pending | not yet in the harness |
| method | gather | pass | differential vs torch |
| method | gcd | pass | differential vs torch |
| method | ge | pass | differential vs torch |
| method | gelu | pass | differential vs torch |
| method | geometric_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | ger | pending | not yet in the harness |
| method | grouped_count | pending | not yet in the harness |
| method | grouped_max | pending | not yet in the harness |
| method | grouped_mean | pending | not yet in the harness |
| method | grouped_median | pending | not yet in the harness |
| method | grouped_min | pending | not yet in the harness |
| method | grouped_mode | pending | not yet in the harness |
| method | grouped_std | pending | not yet in the harness |
| method | grouped_sum | pending | not yet in the harness |
| method | grouped_var | pending | not yet in the harness |
| method | gt | pass | differential vs torch |
| method | hardshrink | pass | differential vs torch |
| method | hardsigmoid | pass | differential vs torch |
| method | hardswish | pass | differential vs torch |
| method | has_sensitivity | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | heaviside | pass | differential vs torch |
| method | hilbert | pending | not yet in the harness |
| method | histc | pending | not yet in the harness |
| method | histogram | pending | not yet in the harness |
| method | host | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | hsplit | pending | not yet in the harness |
| method | hypot | pass | differential vs torch |
| method | i0 | pass | differential vs torch |
| method | idct | pending | not yet in the harness |
| method | idst | pending | not yet in the harness |
| method | ifft | pass | differential vs torch |
| method | ifftshift | pending | not yet in the harness |
| method | igamma | pass | differential vs torch |
| method | igammac | pass | differential vs torch |
| method | imag | pass | differential vs torch |
| method | index | pending | not yet in the harness |
| method | index_add | pass | differential vs torch |
| method | index_copy | pass | differential vs torch |
| method | index_fill | pass | differential vs torch |
| method | index_put | pending | not yet in the harness |
| method | index_put_ | pending | not yet in the harness |
| method | index_reduce | pending | not yet in the harness |
| method | index_select | pass | differential vs torch |
| method | inner | pass | differential vs torch |
| method | intersect1d | pending | not yet in the harness |
| method | intersection | pending | not yet in the harness |
| method | intersection_along | pending | not yet in the harness |
| method | invalid | pending | not yet in the harness |
| method | invalid_index | pending | not yet in the harness |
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
| method | isin | pending | not yet in the harness |
| method | isinf | pass | differential vs torch |
| method | isnan | pass | differential vs torch |
| method | isneginf | pass | differential vs torch |
| method | isposinf | pass | differential vs torch |
| method | isreal | pass | differential vs torch |
| method | istft | pending | not yet in the harness |
| method | item | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | items | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | kron | pass | differential vs torch |
| method | kthvalue | pass | differential vs torch |
| method | kurtosis | pending | accessor over PlussMa: needs its own oracle |
| method | layer_norm | pending | not yet in the harness |
| method | lcm | pass | differential vs torch |
| method | ldexp | pass | differential vs torch |
| method | le | pass | differential vs torch |
| method | leaky_relu | pass | differential vs torch |
| method | lerp | pass | differential vs torch |
| method | lgamma | pass | differential vs torch |
| method | linearalg | pending | accessor over PlussMa: needs its own oracle |
| method | log | pass | differential vs torch |
| method | log10 | pass | differential vs torch |
| method | log1p | pass | differential vs torch |
| method | log2 | pass | differential vs torch |
| method | log_normal_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | log_softmax | pass | differential vs torch |
| method | logaddexp | pass | differential vs torch |
| method | logaddexp2 | pass | differential vs torch |
| method | logcumsumexp | pass | differential vs torch |
| method | logical_and | pass | differential vs torch |
| method | logical_not | pass | differential vs torch |
| method | logical_not_ | pending | in-place variant of a covered method |
| method | logical_or | pass | differential vs torch |
| method | logical_xor | pass | differential vs torch |
| method | logit | pass | differential vs torch |
| method | logsumexp | pass | differential vs torch |
| method | lt | pass | differential vs torch |
| method | mT | pending | not yet in the harness |
| method | masked_fill | pass | differential vs torch |
| method | masked_scatter | pending | not yet in the harness |
| method | masked_scatter_ | pending | not yet in the harness |
| method | masked_select | pass | differential vs torch |
| method | max | pass | differential vs torch |
| method | max_pair | pending | not yet in the harness |
| method | maximum | pass | differential vs torch |
| method | mean | pass | differential vs torch |
| method | median | pass | differential vs torch |
| method | min | pass | differential vs torch |
| method | min_pair | pending | not yet in the harness |
| method | minimum | pass | differential vs torch |
| method | mish | pass | differential vs torch |
| method | mode | pass | differential vs torch |
| method | moveaxis | pass | differential vs torch |
| method | movedim | pending | not yet in the harness |
| method | mul | pass | differential vs torch |
| method | multinomial | pending | random generator: needs a distribution test, not an element-wise diff |
| method | mvlgamma | pass | differential vs torch |
| method | nan_to_num | pass | differential vs torch |
| method | nanmean | pass | differential vs torch |
| method | nanmedian | pass | differential vs torch |
| method | nanquantile | pass | differential vs torch |
| method | nanstd | pending | not yet in the harness |
| method | nansum | pass | differential vs torch |
| method | nanvar | pending | not yet in the harness |
| method | narrow_copy | pass | differential vs torch |
| method | ne | pass | differential vs torch |
| method | neg | pass | differential vs torch |
| method | nextafter | pass | differential vs torch |
| method | no_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | nonzero | pass | differential vs torch |
| method | norm | pass | differential vs torch |
| method | normal_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | numel | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | operators | pending | accessor over PlussMa: needs its own oracle |
| method | outer | pass | differential vs torch |
| method | permute | pass | differential vs torch |
| method | pile | pending | not yet in the harness |
| method | platform | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | polygamma | pass | differential vs torch |
| method | pos | pending | not yet in the harness |
| method | positive | pass | differential vs torch |
| method | pow | pass | differential vs torch |
| method | prelu | pending | not yet in the harness |
| method | prime | pending | not yet in the harness |
| method | prod | pass | differential vs torch |
| method | put_ | pending | not yet in the harness |
| method | quantile | pass | differential vs torch |
| method | rad2deg | pass | differential vs torch |
| method | random_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | ravel | pass | differential vs torch |
| method | real | pass | differential vs torch |
| method | reciprocal | pass | differential vs torch |
| method | relu | pass | differential vs torch |
| method | remainder | pass | differential vs torch |
| method | rename | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | renorm | pass | differential vs torch |
| method | repeat | pass | differential vs torch |
| method | repeat_interleave | pass | differential vs torch |
| method | reshape | pending | not yet in the harness |
| method | resize | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | resize_as | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | retain_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | retains_grad | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | reverse | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | rfft | pass | differential vs torch |
| method | roll | pass | differential vs torch |
| method | rot90 | pass | differential vs torch |
| method | round | pass | differential vs torch |
| method | rrelu | pending | random generator: needs a distribution test, not an element-wise diff |
| method | rsqrt | pass | differential vs torch |
| method | scatter | pending | not yet in the harness |
| method | scatter_ | pending | not yet in the harness |
| method | scatter_add | pending | not yet in the harness |
| method | scatter_add_ | pending | not yet in the harness |
| method | scatter_reduce | pending | not yet in the harness |
| method | scatter_reduce_ | pending | not yet in the harness |
| method | scatter_reduce_amax | pending | not yet in the harness |
| method | scatter_reduce_amin | pending | not yet in the harness |
| method | scatter_reduce_sum | pending | not yet in the harness |
| method | select | pass | differential vs torch |
| method | select_scatter | pass | differential vs torch |
| method | selu | pass | differential vs torch |
| method | sensitivity | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | set | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | setdiff1d | pending | not yet in the harness |
| method | setdiff_along | pending | not yet in the harness |
| method | setxor1d | pending | not yet in the harness |
| method | setxor_along | pending | not yet in the harness |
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
| method | skewness | pending | accessor over PlussMa: needs its own oracle |
| method | slice | pending | not yet in the harness |
| method | slice_scatter | pass | differential vs torch |
| method | softmax | pass | differential vs torch |
| method | softplus | pass | differential vs torch |
| method | sort | pass | differential vs torch |
| method | sort_pair | pending | not yet in the harness |
| method | sparse_resize | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | split | pending | not yet in the harness |
| method | split_with_sizes | pending | not yet in the harness |
| method | sqrt | pass | differential vs torch |
| method | square | pass | differential vs torch |
| method | squeeze | pass | differential vs torch |
| method | standardize | pending | accessor over PlussMa: needs its own oracle |
| method | stat | pending | accessor over PlussMa: needs its own oracle |
| method | std | pass | differential vs torch |
| method | stft | pending | not yet in the harness |
| method | storage_version | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | stride | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | strides | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | sub | pass | differential vs torch |
| method | sum | pass | differential vs torch |
| method | sum_to_size | pending | not yet in the harness |
| method | swapaxes | pass | differential vs torch |
| method | swapdims | pending | not yet in the harness |
| method | t | pass | differential vs torch |
| method | take | pass | differential vs torch |
| method | take_along_dim | pass | differential vs torch |
| method | tan | pass | differential vs torch |
| method | tanh | pass | differential vs torch |
| method | tensor | pending | not yet in the harness |
| method | tensor_split | pending | not yet in the harness |
| method | tensordot | pass | differential vs torch |
| method | threshold | pass | differential vs torch |
| method | threshold_ | pending | in-place variant of a covered method |
| method | to | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | topk | pass | differential vs torch |
| method | topk_pair | pending | not yet in the harness |
| method | trace | pass | differential vs torch |
| method | tracks_slope | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | tracks_slope_ | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | transpose | pass | differential vs torch |
| method | traverse | pending | accessor over PlussMa: needs its own oracle |
| method | traverse_put | pending | accessor over PlussMa: needs its own oracle |
| method | traverse_put_ | pending | accessor over PlussMa: needs its own oracle |
| method | traverse_slice | pending | accessor over PlussMa: needs its own oracle |
| method | tril | pass | differential vs torch |
| method | tril_ | pending | in-place variant of a covered method |
| method | triu | pass | differential vs torch |
| method | triu_ | pending | in-place variant of a covered method |
| method | trunc | pass | differential vs torch |
| method | unbind | pending | not yet in the harness |
| method | unflatten | pending | not yet in the harness |
| method | unfold | pass | differential vs torch |
| method | uniform_ | pending | random generator: needs a distribution test, not an element-wise diff |
| method | union1d | pending | not yet in the harness |
| method | unionize | pending | not yet in the harness |
| method | unionize_along | pending | not yet in the harness |
| method | unique | pass | differential vs torch |
| method | unite | pending | not yet in the harness |
| method | unsqueeze | pass | differential vs torch |
| method | unwrap | pending | accessor over PlussMa: needs its own oracle |
| method | var | pass | differential vs torch |
| method | view | n/a | introspection or lifecycle: no numerical oracle; checked by construction in the unit tests |
| method | vsplit | pending | not yet in the harness |
| method | where | pass | differential vs torch |
| method | where_ | pending | in-place variant of a covered method |
| method | xlogy | pass | differential vs torch |
| method | zero | pending | not yet in the harness |
| method | zeta | pass | differential vs torch |
| factory | arange | pending | not yet in the harness |
| factory | bernoulli | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | branch | pending | not yet in the harness |
| factory | complex | pending | not yet in the harness |
| factory | einsum | pending | not yet in the harness |
| factory | empty | pending | not yet in the harness |
| factory | empty_like | pending | not yet in the harness |
| factory | eye | pending | not yet in the harness |
| factory | eye_like | pending | not yet in the harness |
| factory | from_host | pending | not yet in the harness |
| factory | from_torch | pending | not yet in the harness |
| factory | full | pending | not yet in the harness |
| factory | full_like | pending | not yet in the harness |
| factory | inf | pending | not yet in the harness |
| factory | linspace | pending | not yet in the harness |
| factory | logspace | pending | not yet in the harness |
| factory | make | pending | not yet in the harness |
| factory | multinomial | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | nan | pending | not yet in the harness |
| factory | normal | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | ones | pending | not yet in the harness |
| factory | ones_like | pending | not yet in the harness |
| factory | pile | pending | not yet in the harness |
| factory | poisson | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | polar | pending | not yet in the harness |
| factory | print | pending | not yet in the harness |
| factory | rand | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | rand_btw | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | rand_like | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | randint | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | randint_like | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | randn | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | randn_like | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | randperm | pending | random generator: needs a distribution test, not an element-wise diff |
| factory | undefined | pending | not yet in the harness |
| factory | unite | pending | not yet in the harness |
| factory | where | pending | not yet in the harness |
| factory | zeros | pending | not yet in the harness |
| factory | zeros_like | pending | not yet in the harness |

Totals: n/a 45, pass 220, pending 179 (of 444 pages)

