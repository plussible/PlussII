# classic against scikit-learn

This report shows how close `pluss::ai::classic` (the model, preprocessing and metric engine that `lymph` is built on) is to
scikit-learn: the **same data, the same settings, the same score**, side by side. It has three parts:

1. [Quality](#1-quality-do-the-numbers-match): do the two libraries reach the same accuracy, R2 and transforms?
2. [Speed](#2-speed): fit and predict times, measured on one machine on one day.
3. [What differs on purpose](#3-differences-that-are-conventions-not-errors) and [what was not measured](#4-what-was-not-measured).

The `lymph` interface over the same engine has [its own report](LYMPH_REPORT.md).

> Read this first: these are dated measurements on one machine, not guarantees. Quality columns are reproducible anywhere.
> Section 2 (time) was measured on a cluster node allocated whole to the run, on Linux; the quality tables of section 1 were
> produced on an Apple laptop and agree with the Linux run to the digits shown, except where section 2 prints a different
> score. The commands to re-run everything are in [section 5](#5-how-to-reproduce).

## How the comparison was made

- **Same inputs.** A Python script generates each data set once (fixed seed 0), writes it as raw float64 files, and both
  libraries read exactly those arrays. Nothing is re-sampled per library.
- **Same score.** Each library saves its predictions; one piece of Python code scores both outputs, so a metric is never
  computed two different ways.
- **Same settings.** Each library's defaults unless stated (the full list is in
  [the benchmark notes](CLASSIC_SKLEARN_BENCHMARKING.md)). Ensembles that take `n_jobs` were timed with all
  cores and with one.
- **Data sets.** Regression: 20 000 training rows, 5 000 test rows, 20 features (10 informative). Classification: 20 000 and
  5 000 rows, 20 features (10 informative, 4 redundant), two classes. Kernel machine: 2 000 and 1 000 rows. Clustering:
  20 000 rows, 10 features, 8 centres. Preprocessing: 50 000 rows by 12 columns, 4 skewed and 4 on a different scale.

Quality (section 1): Apple M1 Pro, 10 cores, macOS 27.2.1, Release (Apple clang 21, arm64), scikit-learn 1.8.0, 2026-12-15.

| Item (section 2, speed) | Value |
|---|---|
| Date | 2026-12-28, source revision `1863a152f` |
| Machine | a university-cluster compute node used exclusively by this run: two Intel Xeon Gold 5320, 52 cores (one thread each), Rocky Linux 8.10 |
| Build | Release (`-O3`), conda-forge GCC 13.2.0, x86-64, CPU only; no CPU BLAS is linked on Linux in this revision |
| Reference library | scikit-learn 1.10.0, numpy 2.2.6 (OpenBLAS limited to 32 threads, OpenMP 52) |
| Load | none besides the benchmark (load average 0.65 before the run), so the time columns carry no noise from other work |

## 1. Quality: do the numbers match?

**Models.** "Difference" is classic minus scikit-learn; for accuracy and R2 higher is better, for inertia lower is better.

| model | what is scored | classic | scikit-learn | difference |
|---|---|---:|---:|---:|
| linear_reg | test R2 | 0.99917 | 0.99917 (sklearn) | +0.00000 |
| logistic_clf | test accuracy | 0.7682 | 0.7684 (sklearn) | -0.00020 |
| tree_clf | test accuracy | 0.8772 | 0.8784 (sklearn) | -0.00120 |
| tree_reg | test R2 | 0.70285 | 0.70538 (sklearn) | -0.00253 |
| forest_clf | test accuracy | 0.9502 | 0.9476 (sklearn n_jobs=-1) | +0.00260 |
| forest_reg | test R2 | 0.90247 | 0.90635 (sklearn n_jobs=-1) | -0.00388 |
| boost_clf | test accuracy | 0.8938 | 0.8938 (sklearn GradientBoosting) | +0.00000 |
| boost_reg | test R2 | 0.95956 | 0.95956 (sklearn GradientBoosting) | +0.00000 |
| adaboost_clf | test accuracy | 0.8076 | 0.8032 (sklearn) | +0.00440 |
| bagging_clf | test accuracy | 0.9376 | 0.934 (sklearn n_jobs=-1) | +0.00360 |
| knn_clf | test accuracy | 0.9376 | 0.9376 (sklearn) | +0.00000 |
| knn_reg | test R2 | 0.76058 | 0.76058 (sklearn) | +0.00000 |
| bayes_clf | test accuracy | 0.7978 | 0.7978 (sklearn) | +0.00000 |
| svm_clf | test accuracy | 0.963 | 0.963 (sklearn) | +0.00000 |
| kmeans | inertia (lower is better) | 7.9646e+05 | 7.9646e+05 (sklearn) | +0.00000 |
| pca | variance kept by 5 components | 0.76498 | 0.76498 (sklearn) | +0.00000 |

How to read it:

- **Identical to the printed precision (difference 0):** linear regression, gradient boosting (both tasks), neighbours (both),
  Gaussian Bayes, the RBF kernel machine, k-means (same inertia), PCA (same variance kept). Same algorithm, same answer.
- **Within 0.003 or 0.004 and in either direction:** logistic regression (-0.0002), decision trees (-0.0012 and -0.0025),
  random forests (+0.0026 and -0.0039), bagging (+0.0036), AdaBoost (+0.0044). These models use random choices (bootstrap
  rows, feature subsets, tie-breaking), so two correct implementations land near each other rather than on each other.
  Neither library is systematically ahead.
- **A known gap:** scikit-learn's `HistGradientBoosting` scores higher than any plain gradient booster (accuracy 0.943, R2
  0.983 on this data) because it bins features and grows leaf-wise trees. classic has no histogram booster; the comparison
  above uses the like-for-like `GradientBoosting`, where the two are identical.

**Preprocessing.** Each transform's output compared element by element with scikit-learn's.

| transform | largest absolute difference from scikit-learn's output |
|---|---:|
| standard_scaler | 0 |
| minmax_scaler | 2.2e-16 |
| robust_scaler | 1.4e-14 |
| maxabs_scaler | 0 |
| quantile_map | 0.011909 |
| power_map | 5.5748e-07 |
| polynomial_lift | 0 |

- Standard, min-max, max-abs and robust scaling, and polynomial expansion agree to floating-point rounding (at most 1.4e-14).
- Power map (Yeo-Johnson) agrees to 5.6e-7 after a continuous refinement of the exponent (see section 3).
- Quantile map differs by 0.012 because scikit-learn approximates; classic uses every training row (see section 3).

### A bug this comparison found and fixed

The first run of this benchmark showed classic's gradient boosting at R2 0.721 and AdaBoost at 0.952, against scikit-learn's
0.960 and 0.803. Cause: classic grew every boosting tree to unlimited depth, so each tree memorised the noise. Fix:
`EnsembleFamilyOptions` gained `max_depth`, defaulting to each method's usual depth (3 for gradient boosting and for the
AdaBoost regressor, 1 for the AdaBoost classifier, unlimited for forests). After the fix the table above shows identical
gradient-boosting scores. A regression test keeps it fixed: `nodej_boosting_quality_test` (a fixed noisy data set, both
boosters must reach scikit-learn's level).

| case | before the fix | after the fix | scikit-learn |
|---|---:|---:|---:|
| gradient boosting, classification (accuracy) | 0.8772 | 0.8938 | 0.8938 |
| gradient boosting, regression (R2) | 0.72133 | 0.95956 | 0.95956 |
| AdaBoost, classification (accuracy) | 0.952 | 0.8076 | 0.8032 |

(AdaBoost's earlier 0.952 was the unlimited-depth trees overfitting; the fair stump-based figure is 0.8076.)

## 2. Speed

Median of 3 to 7 fits (3 for the slow ensembles) and the same number of predicts, after one warm-up. Milliseconds, on the
machine above. For models with an `n_jobs` option the scikit-learn column is the all-cores run. "classic is faster" means the
scikit-learn time divided by the classic time is at least 1.1; between 0.91 and 1.1 is level.

| model | classic fit ms | scikit-learn fit ms | fit: classic is | classic predict ms | scikit-learn predict ms | predict: classic is |
|---|---:|---:|---|---:|---:|---|
| linear_reg | 20.09 | 7.527 (sklearn) | 2.7x slower | 0.5084 | 0.1715 | 3.0x slower |
| logistic_clf | 90.38 | 25.77 (sklearn) | 3.5x slower | 0.6635 | 0.249 | 2.7x slower |
| tree_clf | 227.9 | 593.5 (sklearn) | 2.6x faster | 0.9655 | 0.8322 | 1.2x slower |
| tree_reg | 244.1 | 404.9 (sklearn) | 1.7x faster | 1.62 | 1.385 | 1.2x slower |
| forest_clf | 745.9 | 307.2 (sklearn n_jobs=-1) | 2.4x slower | 8.988 | 28.75 | 3.2x faster |
| forest_reg | 681 | 652.2 (sklearn n_jobs=-1) | level | 12.27 | 29.6 | 2.4x faster |
| boost_clf | 1709 | 1.239e+04 (sklearn GradientBoosting) | 7.3x faster | 7.745 | 8.044 | level |
| boost_reg | 1455 | 1.215e+04 (sklearn GradientBoosting) | 8.4x faster | 7.158 | 8.738 | 1.2x faster |
| adaboost_clf | 843.7 | 2649 (sklearn) | 3.1x faster | 3.934 | 16.49 | 4.2x faster |
| bagging_clf | 2279 | 646.5 (sklearn n_jobs=-1) | 3.5x slower | 5.559 | 30.48 | 5.5x faster |
| knn_clf | 4.271 | 6.261 (sklearn) | 1.5x faster | 2991 | 26.12 | 114.5x slower |
| knn_reg | 1.273 | 5.782 (sklearn) | 4.5x faster | 3096 | 23.36 | 132.5x slower |
| bayes_clf | 5.37 | 5.783 (sklearn) | level | 1.503 | 1.309 | 1.1x slower |
| svm_clf | 209.1 | 49.23 (sklearn) | 4.2x slower | 63.66 | 30.03 | 2.1x slower |
| kmeans | 736 | 220.6 (sklearn) | 3.3x slower | 3.491 | 1.122 | 3.1x slower |
| pca | 22.76 | 2.079 (sklearn) | 10.9x slower | 1.62 | 0.5646 | 2.9x slower |
| standard_scaler | 4.375 | 9.425 (sklearn) | 2.2x faster | 1.004 | 2.054 | 2.0x faster |
| minmax_scaler | 7.203 | 6.608 (sklearn) | level | 1.763 | 1.843 | level |
| robust_scaler | 91.64 | 28.92 (sklearn) | 3.2x slower | 1.011 | 2.006 | 2.0x faster |
| maxabs_scaler | 4.015 | 4.424 (sklearn) | 1.1x faster | 0.862 | 1.461 | 1.7x faster |
| quantile_map | 262.5 | 123.8 (sklearn) | 2.1x slower | 232.1 | 109.2 | 2.1x slower |
| power_map | 1.375e+04 | 993.7 (sklearn) | 13.8x slower | 46.55 | 25.86 | 1.8x slower |
| polynomial_lift | 46.02 | 27.36 (sklearn) | 1.7x slower | 48.44 | 26.65 | 1.8x slower |

Summary:

- **Faster fits:** gradient boosting against `GradientBoosting` (7.3x classification, 8.4x regression; `HistGradientBoosting` fits 5.2x and 4.7x faster than classic), AdaBoost (3.1x), decision trees (2.6x and 1.7x), neighbour fit (1.5x and 4.5x), the standard scaler (2.2x) and the max-abs scaler (1.1x). Gaussian Bayes, forest regression and the min-max scaler are level.
- **Faster predicts:** random forests (3.2x and 2.4x), AdaBoost (4.2x), bagging (5.5x), boosting regression (1.2x), and the standard, robust and max-abs scalers (2.1x, 2.0x, 1.7x).
- **Slower, and known:**
  - Matrix-product work: linear regression 2.7x, logistic regression 3.5x, PCA 11x, the kernel machine 4.2x (2.1x predict), k-means 3.3x for the identical inertia.
  - Neighbour prediction is 114x slower (3.0 s against 26 ms for 5 000 queries on 20 000 rows).
  - Random-forest classification fit 2.4x and bagging fit 3.6x slower than the all-cores run (classification is 9.6x faster than the one-core run, 0.75 s against 7.2 s).
  - The robust scaler 3.1x, the quantile map 2.1x, the power map 14x (13.8 s against 0.99 s), polynomial expansion 1.7x.
  - Tiny predicts (linear, logistic): 0.5 to 0.7 ms against 0.17 to 0.25 ms.

Speed parity is not claimed. The Apple laptop measurement that [the benchmark notes](CLASSIC_SKLEARN_BENCHMARKING.md) keep
as an earlier measurement ran matrix products through Apple's Accelerate; this Linux build links no CPU BLAS, and the matrix-product rows
above are where that shows.

## 3. Differences that are conventions, not errors

- **Quantile map.** classic ranks each value against every training row, so it equals the exact mid-rank (to 1e-5).
  scikit-learn's `QuantileTransformer` fits 1000 landmarks on a random subsample of at most 10 000 rows by default. Raising its
  subsample to all rows cuts the gap from 0.0119 to 0.0008, and one landmark per row brings it to 1e-5. The 0.012 is
  scikit-learn's approximation.
- **Power map.** The Yeo-Johnson exponent used to come from a 0.05 grid only (largest output difference 0.0697). A golden-section
  refinement inside the two best cells now follows the grid, giving 5.6e-7.
- **R2 on a constant truth.** Undefined mathematically. classic and scikit-learn now agree: 1.0 for an exact fit, 0.0 otherwise
  (classic used to return 0 in one code path and an inverted value in another; fixed and covered by tests).
- **Binary precision, recall and F1.** With two classes classic and `lymph` report the positive class, as scikit-learn does
  (hard-label metrics used to report the mean over both classes, which made Sensitivity and Specificity identical; fixed).
  With three or more classes they report the macro average. See the [lymph report](LYMPH_REPORT.md#bugs-found-by-the-audit-all-fixed).

## 4. What was not measured

Other kernel and linear objectives (hinge, robust, elastic net); regularised fits (the penalty conventions differ between the
libraries); cross-validation and tuning speed; sparse input against scikit-learn (the sparse models equal the dense ones, see the [lymph report](LYMPH_REPORT.md)); Float32, MPS and CUDA; isolation forest. The cost of the
`lymph` layer over `classic` has its own [overhead report](LYMPH_OVERHEAD_BENCHMARKING.md), and its correctness is covered in the [lymph report](LYMPH_REPORT.md).
There is also a [comparison against MATLAB](CLASSIC_MATLAB_BENCHMARKING.md).

## 5. How to reproduce

Programs: [`classic_bench.cpp`](../../PlussAI/benchmarks/classic_bench.cpp) and [`classic_vs_sklearn.py`](../../PlussAI/benchmarks/classic_vs_sklearn.py).
Raw output of the runs: [boosting-fixed run](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15_after_boosting_fix.txt)
and [first run](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15.txt). The full settings per model, the exact
commands and the history of every row are in [the benchmark notes](CLASSIC_SKLEARN_BENCHMARKING.md).
