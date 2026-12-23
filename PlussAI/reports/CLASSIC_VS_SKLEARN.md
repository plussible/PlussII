# classic against scikit-learn

This report shows how close `pluss::ai::classic` (the model, preprocessing and metric engine that `lymph` is built on) is to
scikit-learn: the **same data, the same settings, the same score**, side by side. It has three parts:

1. [Quality](#1-quality-do-the-numbers-match): do the two libraries reach the same accuracy, R2 and transforms?
2. [Speed](#2-speed): fit and predict times, measured on one machine on one day.
3. [What differs on purpose](#3-differences-that-are-conventions-not-errors) and [what was not measured](#4-what-was-not-measured).

The `lymph` interface over the same engine has [its own report](LYMPH_REPORT.md).

> Read this first: these are dated measurements on one laptop, not guarantees. Quality columns are reproducible anywhere.
> Time columns depend on the machine and its load; ratios near 1 are ties. The commands to re-run everything are in
> [section 5](#5-how-to-reproduce).

## How the comparison was made

- **Same inputs.** A Python script generates each data set once (fixed seed 0), writes it as raw float64 files, and both
  libraries read exactly those arrays. Nothing is re-sampled per library.
- **Same score.** Each library saves its predictions; one piece of Python code scores both outputs, so a metric is never
  computed two different ways.
- **Same settings.** Each library's defaults unless stated (the full list is in
  [the benchmark notes](../../Benchmarks/PlussAI/CLASSIC_SKLEARN_BENCHMARKING.md)). Ensembles that take `n_jobs` were timed with all
  cores and with one.
- **Data sets.** Regression: 20 000 training rows, 5 000 test rows, 20 features (10 informative). Classification: 20 000 and
  5 000 rows, 20 features (10 informative, 4 redundant), two classes. Kernel machine: 2 000 and 1 000 rows. Clustering:
  20 000 rows, 10 features, 8 centres. Preprocessing: 50 000 rows by 12 columns, 4 skewed and 4 on a different scale.

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Build | Release, Apple clang 21, arm64, CPU only |
| Reference library | scikit-learn 1.8.0, numpy 2.4.3, scipy 1.17.1 (OpenBLAS, 10 threads) |
| Load | other jobs were running (load average 3 to 7), so small time differences are noise |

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

Median of 3 to 7 fits (3 for the slow ensembles) and the same number of predicts, after one warm-up. Milliseconds, one
machine, one day, a loaded machine. For models with an `n_jobs` option the scikit-learn column is the all-cores run.

| model | classic fit ms | scikit-learn fit ms | fit: classic is | classic predict ms | scikit-learn predict ms | predict: classic is |
|---|---:|---:|---|---:|---:|---|
| linear_reg | 1.621 | 7.992 (sklearn) | 4.9x faster | 0.2827 | 0.06696 | 4.2x slower |
| logistic_clf | 10.03 | 14.69 (sklearn) | 1.5x faster | 0.3083 | 0.101 | 3.1x slower |
| tree_clf | 150.4 | 411.9 (sklearn) | 2.7x faster | 0.8531 | 0.5151 | 1.7x slower |
| tree_reg | 163.7 | 311.3 (sklearn) | 1.9x faster | 1.013 | 0.8631 | 1.2x slower |
| forest_clf | 1128 | 711.2 (sklearn n_jobs=-1) | 1.6x slower | 14.67 | 26.18 | 1.8x faster |
| forest_reg | 1337 | 2661 (sklearn n_jobs=-1) | 2.0x faster | 21.49 | 24.97 | 1.2x faster |
| boost_clf | 1524 | 9693 (sklearn GradientBoosting) | 6.4x faster | 6.74 | 5.262 | 1.3x slower |
| boost_reg | 1449 | 9457 (sklearn GradientBoosting) | 6.5x faster | 4.232 | 6.542 | 1.5x faster |
| adaboost_clf | 820.8 | 1955 (sklearn) | 2.4x faster | 2.436 | 8.528 | 3.5x faster |
| bagging_clf | 2251 | 1868 (sklearn n_jobs=-1) | 1.2x slower | 8.105 | 38.67 | 4.8x faster |
| knn_clf | 3.008 | 3.601 (sklearn) | 1.2x faster | 2024 | 66.49 | 30.4x slower |
| knn_reg | 1.626 | 2.88 (sklearn) | 1.8x faster | 2143 | 66.56 | 32.2x slower |
| bayes_clf | 4.462 | 4.136 (sklearn) | 1.1x slower | 0.7653 | 1.314 | 1.7x faster |
| svm_clf | 36.05 | 37.55 (sklearn) | level | 20.12 | 28.27 | 1.4x faster |
| kmeans | 534.2 | 33.69 (sklearn) | 15.9x slower | 1.558 | 0.4694 | 3.3x slower |
| pca | 3.896 | 1.112 (sklearn) | 3.5x slower | 0.6465 | 0.6998 | 1.1x faster |
| standard_scaler | 7.093 | 4.565 (sklearn) | 1.6x slower | 1.878 | 1.022 | 1.8x slower |
| minmax_scaler | 9.757 | 2.684 (sklearn) | 3.6x slower | 3.343 | 1.142 | 2.9x slower |
| robust_scaler | 138.1 | 20.48 (sklearn) | 6.7x slower | 1.723 | 1.144 | 1.5x slower |
| maxabs_scaler | 5.101 | 2.071 (sklearn) | 2.5x slower | 1.631 | 0.8462 | 1.9x slower |
| quantile_map | 519.5 | 87.84 (sklearn) | 5.9x slower | 473.7 | 75.81 | 6.2x slower |
| power_map | 7051 | 370.5 (sklearn) | 19.0x slower | 21.88 | 14.88 | 1.5x slower |
| polynomial_lift | 15.09 | 21.61 (sklearn) | 1.4x faster | 15.08 | 22 | 1.5x faster |

Summary:

- **Faster fits:** linear and logistic regression, decision trees (2.7x and 1.9x), random-forest regression (2.0x),
  gradient boosting (6.4x and 6.5x against `GradientBoosting`; about level with `HistGradientBoosting` at 2.7 s and 3.3 s),
  AdaBoost (2.4x), neighbour fit, polynomial expansion. The kernel machine and Gaussian Bayes are level.
- **Faster predicts:** random forests, boosting regression, AdaBoost (3.5x), bagging (4.8x), Bayes, the kernel machine.
- **Slower, and known:**
  - Neighbour prediction is about 30x slower (2.0 s against 66 ms for 5 000 queries on 20 000 rows).
  - k-means fit is 16x slower for the identical inertia.
  - PCA fit is 3.5x slower; the scalers are 1.6x to 6.7x slower; the quantile map 5.9x and the power map about 19x slower.
  - Tiny predicts (linear, logistic) cost 0.3 ms against 0.07 to 0.1 ms: a fixed per-call cost.
  - Random-forest classification fit is 1.6x slower than the all-cores run (but 4x faster than the one-core run, 1.1 s against 5.0 s).

Speed parity is not claimed. The slower rows are a work list, not hidden.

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
`lymph` layer over `classic` has its own [overhead report](../../Benchmarks/PlussAI/LYMPH_OVERHEAD_BENCHMARKING.md), and its correctness is covered in the [lymph report](LYMPH_REPORT.md).
There is also a [comparison against MATLAB](../../Benchmarks/PlussAI/CLASSIC_MATLAB_BENCHMARKING.md).

## 5. How to reproduce

Programs: [`classic_bench.cpp`](../benchmarks/classic_bench.cpp) and [`classic_vs_sklearn.py`](../benchmarks/classic_vs_sklearn.py).
Raw output of the runs: [boosting-fixed run](../benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15_after_boosting_fix.txt)
and [first run](../benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15.txt). The full settings per model, the exact
commands and the history of every row are in [the benchmark notes](../../Benchmarks/PlussAI/CLASSIC_SKLEARN_BENCHMARKING.md).
