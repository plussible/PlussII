# classic models against scikit-learn

Fit time, predict time and a quality score for the models that exist in both `pluss::ai::classic` and scikit-learn, on the
same arrays. Quality is computed by one piece of Python code from each library's saved output, so the two are scored the same
way. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-28 |
| Source revision | `1863a152f` (the programs are the ones in this repository; nothing else was changed) |
| Machine | A compute node of the university cluster, used exclusively (no other job on it): two Intel Xeon Gold 5320, 52 cores (one thread each), Rocky Linux 8.10, x86-64 |
| Build | Release (`-O3 -DNDEBUG`), conda-forge GCC 13.2.0, CPU only; no CPU BLAS provider is linked on Linux in this revision, so matrix products use the portable routines |
| Python side | python 3.12: scikit-learn 1.10.0, numpy 2.2.6 (OpenBLAS limited to 32 threads, OpenMP 52); classic: library defaults (all hardware threads) |
| Load | None besides the benchmark: the node was allocated whole to this run (load average 0.65 before it), so the times are not inflated by other work. |

An earlier measurement on an Apple laptop that other sessions were also using is kept [at the end](#earlier-measurement-apple-m1-pro-a-loaded-machine).

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussAI/benchmarks/classic_bench.cpp build_cpp_env/classic_bench
python3 -W ignore PlussAI/benchmarks/classic_vs_sklearn.py build_cpp_env/classic_bench --work /tmp/classic_data
```

On Linux (the cluster run above) the program is a `pluss` target, built and run without CMake:

```bash
tool/pluss build --release --target classic_bench --build-dir <a build folder>
OPENBLAS_NUM_THREADS=32 python3 -W ignore PlussAI/benchmarks/classic_vs_sklearn.py <a build folder>/bin/classic_bench --work /tmp/classic_data
```

where `classic_bench` is declared as a test target with `sources = ["PlussAI/benchmarks/classic_bench.cpp"]` and `deps = ["pluss"]`.
numpy's OpenBLAS is limited to 32 threads because a run with its default of one thread per hardware thread crashed (segmentation fault in the Python process) on a 256-thread node.

`--only forest_clf,kmeans` runs chosen cases; `--json out.json` saves the numbers. The script generates the data with seed 0,
writes it as raw float64 files, runs `classic_bench`, times scikit-learn on the same arrays, and prints the table. Times are
medians in milliseconds of 3 to 7 fits (3 for the slow ensembles) and of the same number of predicts, after one warm-up fit.

Data (float64, seed 0 for every generator):
- `reg`: `make_regression`, 20 000 training rows and 5 000 test rows, 20 features (10 informative), noise 5.
- `clf`: `make_classification`, 20 000 training and 5 000 test rows, 20 features (10 informative, 4 redundant), two classes.
- `small`: `make_classification` seed 1, 2 000 training and 1 000 test rows, for the kernel machine.
- `blobs`: `make_blobs`, 20 000 rows, 10 features, 8 centres, spread 2.
- `prep`: 50 000 rows by 12 standard-normal columns, 4 of them exponentiated (skewed), 4 scaled by 50 and shifted by 10.

Settings are each library's defaults unless stated. classic: linear (no regularisation), tree (Gini or MSE, unlimited depth),
ensemble (100 learners for forest and boosting, 50 for bagging and AdaBoost; AdaBoost with learning rate 1.0, as in scikit-learn), neighbour (k = 5, standardised), Gaussian Bayes,
RBF kernel machine, k-means (8 clusters, 4 restarts, 300 iterations), PCA (5 components). scikit-learn: `LinearRegression`,
`LogisticRegression(C=inf)`, `DecisionTree*`, `RandomForest*(100)`, `GradientBoosting*(100)` and `HistGradientBoosting*(100)`,
`AdaBoostClassifier(50)` (its default depth-1 base learner), `BaggingClassifier(50)`, `StandardScaler` + `KNeighbors*(5)`,
`GaussianNB`, `SVC(rbf)`, `KMeans(8, n_init=4)`, `PCA(5)`, and the matching scalers and transformers. Ensembles that take
`n_jobs` are timed with `n_jobs=-1` and `n_jobs=1`. For preprocessing, "fit" is fit-and-transform and "predict" is a second
transform; the quality column is the largest absolute difference from scikit-learn's output. For k-means the score is the
within-cluster sum of squares computed from the labels; for PCA it is the share of variance kept.

Raw output: [`classic_vs_sklearn_darwin_arm64_2026-12-15.txt`](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15.txt).

## Results (milliseconds)

Raw output: [`classic_vs_sklearn_linux_x86_64_2026-12-28.txt`](../../PlussAI/benchmarks/classic_vs_sklearn_linux_x86_64_2026-12-28.txt).

| case | library | fit ms | predict ms | quality | quality measure |
|---|---|---:|---:|---:|---|
| linear_reg | pluss classic | 20.09 | 0.5084 | 0.99917 | test R2 |
| linear_reg | sklearn | 7.527 | 0.1715 | 0.99917 | test R2 |
| logistic_clf | pluss classic | 90.38 | 0.6635 | 0.7682 | test accuracy |
| logistic_clf | sklearn | 25.77 | 0.249 | 0.7684 | test accuracy |
| tree_clf | pluss classic | 227.9 | 0.9655 | 0.8772 | test accuracy |
| tree_clf | sklearn | 593.5 | 0.8322 | 0.8784 | test accuracy |
| tree_reg | pluss classic | 244.1 | 1.62 | 0.70613 | test R2 |
| tree_reg | sklearn | 404.9 | 1.385 | 0.70658 | test R2 |
| forest_clf | pluss classic | 745.9 | 8.988 | 0.9502 | test accuracy |
| forest_clf | sklearn n_jobs=-1 | 307.2 | 28.75 | 0.9476 | test accuracy |
| forest_clf | sklearn n_jobs=1 | 7157 | 69.4 | 0.9476 | test accuracy |
| forest_reg | pluss classic | 681 | 12.27 | 0.90149 | test R2 |
| forest_reg | sklearn n_jobs=-1 | 652.2 | 29.6 | 0.90625 | test R2 |
| forest_reg | sklearn n_jobs=1 | 2.421e+04 | 145 | 0.90625 | test R2 |
| boost_clf | pluss classic | 1709 | 7.745 | 0.8938 | test accuracy |
| boost_clf | sklearn GradientBoosting | 1.239e+04 | 8.044 | 0.8938 | test accuracy |
| boost_clf | sklearn HistGradientBoosting | 330.1 | 3.231 | 0.9472 | test accuracy |
| boost_reg | pluss classic | 1455 | 7.158 | 0.95956 | test R2 |
| boost_reg | sklearn GradientBoosting | 1.215e+04 | 8.738 | 0.95956 | test R2 |
| boost_reg | sklearn HistGradientBoosting | 308.3 | 3.294 | 0.9826 | test R2 |
| adaboost_clf | pluss classic | 843.7 | 3.934 | 0.8086 | test accuracy |
| adaboost_clf | sklearn | 2649 | 16.49 | 0.8032 | test accuracy |
| bagging_clf | pluss classic | 2279 | 5.559 | 0.9376 | test accuracy |
| bagging_clf | sklearn n_jobs=-1 | 646.5 | 30.48 | 0.9338 | test accuracy |
| bagging_clf | sklearn n_jobs=1 | 1.81e+04 | 43.69 | 0.9338 | test accuracy |
| knn_clf | pluss classic | 4.271 | 2991 | 0.9376 | test accuracy |
| knn_clf | sklearn | 6.261 | 26.12 | 0.9376 | test accuracy |
| knn_reg | pluss classic | 1.273 | 3096 | 0.76058 | test R2 |
| knn_reg | sklearn | 5.782 | 23.36 | 0.76058 | test R2 |
| bayes_clf | pluss classic | 5.37 | 1.503 | 0.7978 | test accuracy |
| bayes_clf | sklearn | 5.783 | 1.309 | 0.7978 | test accuracy |
| svm_clf | pluss classic | 209.1 | 63.66 | 0.963 | test accuracy |
| svm_clf | sklearn | 49.23 | 30.03 | 0.963 | test accuracy |
| kmeans | pluss classic | 736 | 3.491 | 7.9646e+05 | inertia (lower is better) |
| kmeans | sklearn | 220.6 | 1.122 | 7.9646e+05 | inertia (lower is better) |
| pca | pluss classic | 22.76 | 1.62 | 0.76498 | variance kept by 5 components |
| pca | sklearn | 2.079 | 0.5646 | 0.76498 | variance kept by 5 components |
| standard_scaler | pluss classic | 4.375 | 1.004 | 0 | max |diff| vs sklearn |
| standard_scaler | sklearn | 9.425 | 2.054 | 0 | max |diff| vs sklearn |
| minmax_scaler | pluss classic | 7.203 | 1.763 | 2.2204e-16 | max |diff| vs sklearn |
| minmax_scaler | sklearn | 6.608 | 1.843 | 0 | max |diff| vs sklearn |
| robust_scaler | pluss classic | 91.64 | 1.011 | 1.4211e-14 | max |diff| vs sklearn |
| robust_scaler | sklearn | 28.92 | 2.006 | 0 | max |diff| vs sklearn |
| maxabs_scaler | pluss classic | 4.015 | 0.862 | 0 | max |diff| vs sklearn |
| maxabs_scaler | sklearn | 4.424 | 1.461 | 0 | max |diff| vs sklearn |
| quantile_map | pluss classic | 262.5 | 232.1 | 0.015801 | max |diff| vs sklearn |
| quantile_map | sklearn | 123.8 | 109.2 | 0 | max |diff| vs sklearn |
| power_map | pluss classic | 1.375e+04 | 46.55 | 5.6793e-07 | max |diff| vs sklearn |
| power_map | sklearn | 993.7 | 25.86 | 0 | max |diff| vs sklearn |
| polynomial_lift | pluss classic | 46.02 | 48.44 | 0 | max |diff| vs sklearn |
| polynomial_lift | sklearn | 27.36 | 26.65 | 0 | max |diff| vs sklearn |

## Reading the table

Faster than scikit-learn at the same quality: gradient boosting against its `GradientBoosting` (1.7 s against 12.4 s for
classification, 1.5 s against 12.2 s for regression, scores equal), AdaBoost (0.84 s against 2.6 s), decision trees (2.6 times
faster for classification, 1.7 for regression, accuracy and R2 within 0.002), neighbour fit, the standard scaler. Random forests, AdaBoost and
bagging predict 2.4 to 5.5 times faster than scikit-learn's all-cores run (forest classification 9 ms against 29 ms, bagging 5.6 ms against 30 ms).
Random-forest regression fit (681 ms against 652 ms), Gaussian Bayes and the min-max scaler are level.

Slower:
- Everything dominated by matrix products or by many small passes over a table, in this build: linear regression fit 2.7 times, logistic regression 3.5, PCA 11, the kernel machine 4.2, k-means 3.3 (identical inertia), the robust scaler 3.1, polynomial expansion 1.7.
- Neighbour prediction is 114 times slower (3.0 s against 26 ms for 5 000 queries on 20 000 rows); neighbour fit is faster.
- Random-forest classification fit is 2.4 times slower than scikit-learn on all cores (0.75 s against 0.31 s) and 9.6 times faster than its one-core run (7.2 s); bagging fit is 3.6 times slower than the all-cores run. `HistGradientBoosting` fits 5.2 and 4.7 times faster than classic (330 and 308 ms) and scores higher (0.947 against 0.894 for classification, 0.983 against 0.960 for regression).
- The quantile map is 2.1 times slower and the power map 14 times slower (13.8 s against 0.99 s).
- Tiny predicts (linear, logistic) cost 0.5 to 0.7 ms against 0.17 to 0.25 ms.

Quality columns agree with the earlier measurement: gradient boosting matches `GradientBoosting` (R2 0.95956 against 0.95956,
accuracy 0.8938 against 0.8938), k-means reaches the same inertia, PCA the same variance. The quantile map differs from
scikit-learn's by 0.016 and the power map by 5.7e-7, for the reasons below.

Not equivalent to scikit-learn's output (a convention):
- Quantile map: classic ranks against every training row, so it equals the exact mid-rank to 1e-5. scikit-learn's `QuantileTransformer` fits 1000 landmarks on a random subsample of at most 10 000 rows by default; with `subsample` raised to all 50 000 rows the difference falls from 0.0119 to 0.0008, and with a landmark for every row to 1e-5. The 0.012 gap is scikit-learn's approximation.
- Power map: it used to pick the Yeo-Johnson exponent from a grid with step 0.05 only, which put the exponents up to 0.017 off the continuous maximum and gave a largest output difference of 0.0697. The grid is now followed by a golden-section refinement of the likelihood inside the two cells around the best point; the largest difference is 5.6e-7 (re-measured alone, fit 7.1 s against 0.37 s).


## History: measured before the boosting fix

Same data, same Apple M1 Pro, source revision `0acf2d6f7`. The raw output is in [`classic_vs_sklearn_darwin_arm64_2026-12-15.txt`](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15.txt).

| case | library | fit ms | predict ms | quality |
|---|---|---:|---:|---:|
| boost_clf | pluss classic | 1.425e+04 | 18.01 | 0.8772 |
| boost_reg | pluss classic | 1.69e+04 | 23.66 | 0.72133 |
| adaboost_clf | pluss classic | 8278 | 7.754 | 0.952 |

Cause: gradient boosting grew every tree without a depth limit (scikit-learn: depth 3), so each tree reproduced its residuals, noise included, and the sum of 100 such trees behaved like one deep tree (R2 0.721 is a single tree's score on this data). AdaBoost's 0.952 came from the same unlimited-depth base trees, against scikit-learn's one-split stumps; the benchmark also used learning rate 0.1 where scikit-learn's AdaBoost default is 1.0. The fix gives `EnsembleFamilyOptions` a `max_depth` that defaults to each method's usual depth (3 for gradient boosting, 1 for the AdaBoost classifier, 3 for the AdaBoost regressor, unlimited for forests), and the benchmark now passes learning rate 1.0 to AdaBoost. After the fix: raw output [`classic_vs_sklearn_darwin_arm64_2026-12-15_after_boosting_fix.txt`](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15_after_boosting_fix.txt) (the adaboost row of that file was re-measured alone after the benchmark's learning-rate setting changed).

## Not measured

`lymph` (the DataFrame-level interface over the same engine) was not timed separately, so its overhead over `classic` is
unknown. Also not covered: other kernel and linear objectives (hinge, robust, elastic net), regularised fits (the penalty
conventions differ between the libraries), cross-validation and tuning, sparse input, Float32, MPS and CUDA, and isolation forest.

## Earlier measurement: Apple M1 Pro, a loaded machine

Measured on 2026-12-15 on an Apple M1 Pro (10 cores, 16 GB, macOS 27.2.1, Apple clang 21.0.0, scikit-learn 1.8.0, numpy 2.4.3) that other sessions were also using (load average 3 to 7), source revision `2517c7382` plus other sessions' uncommitted work; the boosting rows were re-measured on `0acf2d6f7` plus the boosting depth fix. Ratios near 1 on that table are ties. On that machine matrix products ran through Apple's Accelerate, which this Linux build does not link. Raw output: [`classic_vs_sklearn_darwin_arm64_2026-12-15.txt`](../../PlussAI/benchmarks/classic_vs_sklearn_darwin_arm64_2026-12-15.txt).

| case | library | fit ms | predict ms | quality | quality measure |
|---|---|---:|---:|---:|---|
| linear_reg | pluss classic | 1.621 | 0.2827 | 0.99917 | test R2 |
| linear_reg | sklearn | 7.992 | 0.06696 | 0.99917 | test R2 |
| logistic_clf | pluss classic | 10.03 | 0.3083 | 0.7682 | test accuracy |
| logistic_clf | sklearn | 14.69 | 0.101 | 0.7684 | test accuracy |
| tree_clf | pluss classic | 150.4 | 0.8531 | 0.8772 | test accuracy |
| tree_clf | sklearn | 411.9 | 0.5151 | 0.8784 | test accuracy |
| tree_reg | pluss classic | 163.7 | 1.013 | 0.70285 | test R2 |
| tree_reg | sklearn | 311.3 | 0.8631 | 0.70538 | test R2 |
| forest_clf | pluss classic | 1128 | 14.67 | 0.9502 | test accuracy |
| forest_clf | sklearn n_jobs=-1 | 711.2 | 26.18 | 0.9476 | test accuracy |
| forest_clf | sklearn n_jobs=1 | 5037 | 42.61 | 0.9476 | test accuracy |
| forest_reg | pluss classic | 1337 | 21.49 | 0.90247 | test R2 |
| forest_reg | sklearn n_jobs=-1 | 2661 | 24.97 | 0.90635 | test R2 |
| forest_reg | sklearn n_jobs=1 | 1.9e+04 | 103.7 | 0.90635 | test R2 |
| boost_clf | pluss classic | 1524 | 6.74 | 0.8938 | test accuracy |
| boost_clf | sklearn GradientBoosting | 9693 | 5.262 | 0.8938 | test accuracy |
| boost_clf | sklearn HistGradientBoosting | 2681 | 19.38 | 0.943 | test accuracy |
| boost_reg | pluss classic | 1449 | 4.232 | 0.95956 | test R2 |
| boost_reg | sklearn GradientBoosting | 9457 | 6.542 | 0.95956 | test R2 |
| boost_reg | sklearn HistGradientBoosting | 3263 | 22.14 | 0.98257 | test R2 |
| adaboost_clf | pluss classic | 820.8 | 2.436 | 0.8076 | test accuracy |
| adaboost_clf | sklearn | 1955 | 8.528 | 0.8032 | test accuracy |
| bagging_clf | pluss classic | 2251 | 8.105 | 0.9376 | test accuracy |
| bagging_clf | sklearn n_jobs=-1 | 1868 | 38.67 | 0.934 | test accuracy |
| bagging_clf | sklearn n_jobs=1 | 1.269e+04 | 27.67 | 0.934 | test accuracy |
| knn_clf | pluss classic | 3.008 | 2024 | 0.9376 | test accuracy |
| knn_clf | sklearn | 3.601 | 66.49 | 0.9376 | test accuracy |
| knn_reg | pluss classic | 1.626 | 2143 | 0.76058 | test R2 |
| knn_reg | sklearn | 2.88 | 66.56 | 0.76058 | test R2 |
| bayes_clf | pluss classic | 4.462 | 0.7653 | 0.7978 | test accuracy |
| bayes_clf | sklearn | 4.136 | 1.314 | 0.7978 | test accuracy |
| svm_clf | pluss classic | 36.05 | 20.12 | 0.963 | test accuracy |
| svm_clf | sklearn | 37.55 | 28.27 | 0.963 | test accuracy |
| kmeans | pluss classic | 534.2 | 1.558 | 7.9646e+05 | inertia (lower is better) |
| kmeans | sklearn | 33.69 | 0.4694 | 7.9646e+05 | inertia (lower is better) |
| pca | pluss classic | 3.896 | 0.6465 | 0.76498 | variance kept by 5 components |
| pca | sklearn | 1.112 | 0.6998 | 0.76498 | variance kept by 5 components |
| standard_scaler | pluss classic | 7.093 | 1.878 | 0 | max |diff| vs sklearn |
| standard_scaler | sklearn | 4.565 | 1.022 | 0 | max |diff| vs sklearn |
| minmax_scaler | pluss classic | 9.757 | 3.343 | 2.2204e-16 | max |diff| vs sklearn |
| minmax_scaler | sklearn | 2.684 | 1.142 | 0 | max |diff| vs sklearn |
| robust_scaler | pluss classic | 138.1 | 1.723 | 1.4211e-14 | max |diff| vs sklearn |
| robust_scaler | sklearn | 20.48 | 1.144 | 0 | max |diff| vs sklearn |
| maxabs_scaler | pluss classic | 5.101 | 1.631 | 0 | max |diff| vs sklearn |
| maxabs_scaler | sklearn | 2.071 | 0.8462 | 0 | max |diff| vs sklearn |
| quantile_map | pluss classic | 519.5 | 473.7 | 0.011909 | max |diff| vs sklearn |
| quantile_map | sklearn | 87.84 | 75.81 | 0 | max |diff| vs sklearn |
| power_map | pluss classic | 7051 | 21.88 | 5.5748e-07 | max |diff| vs sklearn |
| power_map | sklearn | 370.5 | 14.88 | 0 | max |diff| vs sklearn |
| polynomial_lift | pluss classic | 15.09 | 15.08 | 0 | max |diff| vs sklearn |
| polynomial_lift | sklearn | 21.61 | 22 | 0 | max |diff| vs sklearn |

### Reading the earlier table

Faster than scikit-learn at the same quality: linear regression fit (1.6 against 8.0), logistic fit (10 against 15), decision
trees (2.7 times faster for classification, 1.9 for regression, accuracy and R2 within 0.003), random forest regression (1.3 s
against 2.7 s with all cores, R2 0.902 against 0.906), polynomial expansion. Random forest classification takes 1.1 s against
0.71 s for scikit-learn on all cores (and 5.0 s on one core), with accuracy 0.950 against 0.948; its predict is faster than
scikit-learn's. Gaussian Bayes and the kernel machine are level with scikit-learn.

Slower:
- Neighbour prediction is about 30 times slower (2.0 s against 66 ms for 5 000 queries on 20 000 rows); fit is level.
- k-means fit is 16 times slower (534 ms against 34 ms) for the identical inertia.
- PCA fit is 3.5 times slower; the scalers are 1.5 to 4 times slower (the robust scaler 6.7); the quantile map 5.9 and the power map 9.2 times slower.
- Gradient boosting fit is now faster than scikit-learn's `GradientBoosting` (1.5 s against 9.7 s for classification, 1.4 s against 9.5 s for regression) and level with `HistGradientBoosting` (2.7 s and 3.3 s).
- Tiny predicts (linear, logistic) cost 0.3 ms against 0.07 to 0.1 ms: fixed call overhead.

Quality: after the boosting fix, gradient boosting matches scikit-learn's `GradientBoosting` (regression R2 0.95956 against 0.95956, classification accuracy 0.8938 against 0.8938). `HistGradientBoosting` still scores higher (R2 0.983, accuracy 0.943) because it bins features into 255 histogram bins and grows leaf-wise trees of up to 31 leaves; classic has no histogram booster, so that gap remains. AdaBoost reaches 0.8076 against scikit-learn's 0.8032 with the same stump base learner and learning rate 1.0.

Not equivalent to scikit-learn's output (a convention):
- Quantile map: classic ranks against every training row, so it equals the exact mid-rank to 1e-5. scikit-learn's `QuantileTransformer` fits 1000 landmarks on a random subsample of at most 10 000 rows by default; with `subsample` raised to all 50 000 rows the difference falls from 0.0119 to 0.0008, and with a landmark for every row to 1e-5. The 0.012 gap is scikit-learn's approximation.
- Power map: it used to pick the Yeo-Johnson exponent from a grid with step 0.05 only, which put the exponents up to 0.017 off the continuous maximum and gave a largest output difference of 0.0697. The grid is now followed by a golden-section refinement of the likelihood inside the two cells around the best point; the largest difference is 5.6e-7 (re-measured alone, fit 7.1 s against 0.37 s).

