# classic models against MATLAB

The models and data of [CLASSIC_SKLEARN_BENCHMARKING.md](CLASSIC_SKLEARN_BENCHMARKING.md) fitted with MATLAB's Statistics and
Machine Learning Toolbox, run together with the pluss classic and scikit-learn rows on the same data on a cluster node used by this run alone
(source revision `1863a152f`). The last column flags a pluss quality score more than 1 % (relative) from MATLAB's. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-28 |
| Machine | A university-cluster compute node used exclusively by this run: two Intel Xeon Gold 5320, 52 cores (one thread each), Rocky Linux 8.10, x86-64 |
| Pluss build | Release (`-O3`), conda-forge GCC 13.2.0, CPU only, no CPU BLAS linked; pluss, scikit-learn 1.10.0 (numpy 2.2.6, OpenBLAS limited to 32 threads) and MATLAB were all run in one job on the same data |
| MATLAB | R2023a, run headless with `matlab -batch`; Statistics and Machine Learning Toolbox; default thread count, no parallel pool |
| Load | None besides the benchmark: the node was allocated whole to this run (load average 0.65 before it). |

The earlier measurement, on an Apple M1 Pro that other sessions were also using, is kept [at the end](#earlier-measurement-apple-m1-pro-a-loaded-machine).

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussAI/benchmarks/classic_bench.cpp build_cpp_env/classic_bench
python3 -W ignore PlussAI/benchmarks/classic_vs_sklearn.py build_cpp_env/classic_bench --work /tmp/classic_data --json /tmp/classic.json
python3 PlussAI/benchmarks/classic_vs_matlab.py /tmp/classic.json /tmp/classic_data
```

On the cluster MATLAB comes from `module load matlab/r2023a`; pass its path with `--matlab $(which matlab)`. The classic program and the scikit-learn run are built and started as in [the scikit-learn notes](CLASSIC_SKLEARN_BENCHMARKING.md).

`classic_vs_matlab.m` reads the same float64 data files and fits: `fitlm`, `fitglm` (binomial), `fitctree`/`fitrtree`,
`fitcensemble`/`fitrensemble` with `Bag` (100 learners for forests, trees using all variables; 50 for bagging), `LogitBoost`
and `LSBoost` (100 cycles, learning rate 0.1), `AdaBoostM1` (50), `fitcknn` (5 neighbours, standardised), `fitcnb`, `fitcsvm` (RBF,
`KernelScale` auto), `kmeans` (8 clusters, 4 replicates, 300 iterations), `pca` (5 components) and `normalize`. Quality is
computed with the same formulas as the Python runner. Times are medians of 3 to 7 fits after one warm-up. MATLAB's predict time
for k-means is a one-iteration assignment pass from fixed centres, an approximation; its scaler rows are one call, so fit and
transform times are the same call. `fitcknn` has no regression counterpart in MATLAB and the robust, max-abs, quantile, power and
polynomial transforms need other functions, so those rows are scikit-learn-only. MATLAB trains single-threaded here (no parallel pool).

Raw output: [`classic_vs_matlab_darwin_arm64_2026-12-15.txt`](../../PlussAI/benchmarks/classic_vs_matlab_darwin_arm64_2026-12-15.txt).

## Results (milliseconds)

Raw output: [`classic_vs_matlab_linux_x86_64_2026-12-28.txt`](../../PlussAI/benchmarks/classic_vs_matlab_linux_x86_64_2026-12-28.txt).

| case | library | fit ms | predict ms | quality | measure | vs MATLAB quality |
|---|---|---:|---:|---:|---|---|
| linear_reg | pluss classic | 20.09 | 0.5084 | 0.99917 | test R2 | same |
| linear_reg | matlab | 28.53 | 1.84 | 0.99917 | test R2 |  |
| linear_reg | sklearn | 7.527 | 0.1715 | 0.99917 | test R2 |  |
| logistic_clf | pluss classic | 90.38 | 0.6635 | 0.7682 | test accuracy | same |
| logistic_clf | matlab | 103.4 | 1.338 | 0.7682 | test accuracy |  |
| logistic_clf | sklearn | 25.77 | 0.249 | 0.7684 | test accuracy |  |
| tree_clf | pluss classic | 227.9 | 0.9655 | 0.8772 | test accuracy | same |
| tree_clf | matlab | 57.56 | 5.118 | 0.8794 | test accuracy |  |
| tree_clf | sklearn | 593.5 | 0.8322 | 0.8784 | test accuracy |  |
| tree_reg | pluss classic | 244.1 | 1.62 | 0.70613 | test R2 | differs |
| tree_reg | matlab | 620.6 | 3.151 | 0.72681 | test R2 |  |
| tree_reg | sklearn | 404.9 | 1.385 | 0.70658 | test R2 |  |
| forest_clf | pluss classic | 745.9 | 8.988 | 0.9502 | test accuracy | differs |
| forest_clf | matlab | 3612 | 161.9 | 0.9376 | test accuracy |  |
| forest_clf | sklearn n_jobs=-1 | 307.2 | 28.75 | 0.9476 | test accuracy |  |
| forest_clf | sklearn n_jobs=1 | 7157 | 69.4 | 0.9476 | test accuracy |  |
| forest_reg | pluss classic | 681 | 12.27 | 0.90149 | test R2 | same |
| forest_reg | matlab | 3123 | 189.3 | 0.90279 | test R2 |  |
| forest_reg | sklearn n_jobs=-1 | 652.2 | 29.6 | 0.90625 | test R2 |  |
| forest_reg | sklearn n_jobs=1 | 2.421e+04 | 145 | 0.90625 | test R2 |  |
| boost_clf | pluss classic | 1709 | 7.745 | 0.8938 | test accuracy | same |
| boost_clf | matlab | 1155 | 87.07 | 0.8892 | test accuracy |  |
| boost_clf | sklearn GradientBoosting | 1.239e+04 | 8.044 | 0.8938 | test accuracy |  |
| boost_clf | sklearn HistGradientBoosting | 330.1 | 3.231 | 0.9472 | test accuracy |  |
| boost_reg | pluss classic | 1455 | 7.158 | 0.95956 | test R2 | differs |
| boost_reg | matlab | 1069 | 41.43 | 0.97285 | test R2 |  |
| boost_reg | sklearn GradientBoosting | 1.215e+04 | 8.738 | 0.95956 | test R2 |  |
| boost_reg | sklearn HistGradientBoosting | 308.3 | 3.294 | 0.9826 | test R2 |  |
| adaboost_clf | pluss classic | 843.7 | 3.934 | 0.8086 | test accuracy | differs |
| adaboost_clf | matlab | 776.3 | 49.77 | 0.9188 | test accuracy |  |
| adaboost_clf | sklearn | 2649 | 16.49 | 0.8032 | test accuracy |  |
| bagging_clf | pluss classic | 2279 | 5.559 | 0.9376 | test accuracy | same |
| bagging_clf | matlab | 1778 | 80.09 | 0.9332 | test accuracy |  |
| bagging_clf | sklearn n_jobs=-1 | 646.5 | 30.48 | 0.9338 | test accuracy |  |
| bagging_clf | sklearn n_jobs=1 | 1.81e+04 | 43.69 | 0.9338 | test accuracy |  |
| knn_clf | pluss classic | 4.271 | 2991 | 0.9376 | test accuracy | same |
| knn_clf | matlab | 10.88 | 31.67 | 0.9376 | test accuracy |  |
| knn_clf | sklearn | 6.261 | 26.12 | 0.9376 | test accuracy |  |
| knn_reg | pluss classic | 1.273 | 3096 | 0.76058 | test R2 |  |
| knn_reg | sklearn | 5.782 | 23.36 | 0.76058 | test R2 |  |
| bayes_clf | pluss classic | 5.37 | 1.503 | 0.7978 | test accuracy | same |
| bayes_clf | matlab | 25.29 | 6 | 0.7978 | test accuracy |  |
| bayes_clf | sklearn | 5.783 | 1.309 | 0.7978 | test accuracy |  |
| svm_clf | pluss classic | 209.1 | 63.66 | 0.963 | test accuracy | same |
| svm_clf | matlab | 64.06 | 2.162 | 0.966 | test accuracy |  |
| svm_clf | sklearn | 49.23 | 30.03 | 0.963 | test accuracy |  |
| kmeans | pluss classic | 736 | 3.491 | 7.9646e+05 | inertia (lower is better) | same |
| kmeans | matlab | 110.9 | 4.433 | 7.9646e+05 | inertia (lower is better) |  |
| kmeans | sklearn | 220.6 | 1.122 | 7.9646e+05 | inertia (lower is better) |  |
| pca | pluss classic | 22.76 | 1.62 | 0.76498 | variance kept by 5 components | same |
| pca | matlab | 10.94 | 1.34 | 0.76498 | variance kept by 5 components |  |
| pca | sklearn | 2.079 | 0.5646 | 0.76498 | variance kept by 5 components |  |
| standard_scaler | pluss classic | 4.375 | 1.004 | 0 | max |diff| vs sklearn |  |
| standard_scaler | matlab | 2.57 | 1.873 | 0 | fit and transform are one call |  |
| standard_scaler | sklearn | 9.425 | 2.054 | 0 | max |diff| vs sklearn |  |
| minmax_scaler | pluss classic | 7.203 | 1.763 | 2.2204e-16 | max |diff| vs sklearn |  |
| minmax_scaler | matlab | 1.649 | 1.281 | 0 | fit and transform are one call |  |
| minmax_scaler | sklearn | 6.608 | 1.843 | 0 | max |diff| vs sklearn |  |
| robust_scaler | pluss classic | 91.64 | 1.011 | 1.4211e-14 | max |diff| vs sklearn |  |
| robust_scaler | sklearn | 28.92 | 2.006 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | pluss classic | 4.015 | 0.862 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | sklearn | 4.424 | 1.461 | 0 | max |diff| vs sklearn |  |
| quantile_map | pluss classic | 262.5 | 232.1 | 0.015801 | max |diff| vs sklearn |  |
| quantile_map | sklearn | 123.8 | 109.2 | 0 | max |diff| vs sklearn |  |
| power_map | pluss classic | 1.375e+04 | 46.55 | 5.6793e-07 | max |diff| vs sklearn |  |
| power_map | sklearn | 993.7 | 25.86 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | pluss classic | 46.02 | 48.44 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | sklearn | 27.36 | 26.65 | 0 | max |diff| vs sklearn |  |

## Accuracy: where pluss differs from MATLAB

- **Gradient boosting:** classification 0.894 against MATLAB's 0.889 (scikit-learn 0.894); regression R2 0.960 against MATLAB's 0.973 (scikit-learn 0.960), a 1.3 % gap that matches scikit-learn's own gradient boosting, which uses the same depth-3 trees; MATLAB's LSBoost uses different tree settings.
- **AdaBoost classification:** 0.808 against MATLAB's 0.919 (scikit-learn 0.803): pluss agrees with scikit-learn's stumps; MATLAB's AdaBoostM1 grows deeper trees by default.
- **Regression tree:** R2 0.706 against 0.727 (scikit-learn 0.705); the two trees differ in their split and stopping defaults.
- **Random forest classification:** pluss scores higher (0.950 against 0.938); the learners are not the same configuration, so this is a difference of method, not an error.
- Linear and logistic regression, classification trees, forest regression, bagging, k-nearest neighbours, naive Bayes, the kernel machine (0.963 against 0.966), k-means (identical inertia) and PCA (identical variance kept) agree.

## Speed

Ratios are MATLAB time divided by pluss time (above 1 means pluss is faster).

- pluss fits faster: linear regression (1.4 times), regression tree (2.5), both forests (4.8 and 4.6), Gaussian Bayes (4.7) and k-nearest neighbours (2.6); logistic regression (1.1) and AdaBoost (0.92) are level.
- pluss predicts faster for every case except k-nearest neighbours, the kernel machine, PCA and the min-max scaler: 5.3 times for the classification tree, 18 and 15 times for the forests, 11 and 5.8 times for gradient boosting, 12.7 times for AdaBoost, 14.4 times for bagging.
- pluss is slower at: k-means fit (0.74 s against 0.11 s, 6.6 times), classification tree fit (4.0 times), the kernel machine (3.3 times fit, 29 times predict), k-nearest-neighbour predict (3.0 s against 32 ms, 94 times), gradient boosting fit (1.5 times for classification, 1.4 for regression), bagging fit (1.3), PCA fit (2.1) and predict (1.2), and the scalers' fits (standard 1.7 times, min-max 4.4).

## Not measured

MATLAB's `fitrknn` equivalent, tuning and cross-validation, parallel pools, sparse data, isolation forest, and the preprocessing
transforms with no direct MATLAB function (robust, max-abs, quantile, power, polynomial).

## Earlier measurement: Apple M1 Pro, a loaded machine

Measured on 2026-12-15 on an Apple M1 Pro (10 cores, 16 GB, macOS 27.2.1, MATLAB R2025b Update 4, scikit-learn on the same data) that other sessions were also using (load average about 11 on 10 cores), so every time in this part is inflated and noisy; treat ratios within 2 times as ties. Source revision `200d20d42` and later. Raw output: [`classic_vs_matlab_darwin_arm64_2026-12-15.txt`](../../PlussAI/benchmarks/classic_vs_matlab_darwin_arm64_2026-12-15.txt).

| case | library | fit ms | predict ms | quality | measure | vs MATLAB quality |
|---|---|---:|---:|---:|---|---|
| linear_reg | pluss classic | 2.325 | 0.288 | 0.99917 | test R2 | same |
| linear_reg | matlab | 74.81 | 1.507 | 0.99917 | test R2 |  |
| linear_reg | sklearn | 8.376 | 0.07383 | 0.99917 | test R2 |  |
| logistic_clf | pluss classic | 15.48 | 0.3962 | 0.7682 | test accuracy | same |
| logistic_clf | matlab | 187.3 | 2.151 | 0.7682 | test accuracy |  |
| logistic_clf | sklearn | 16.21 | 0.109 | 0.7684 | test accuracy |  |
| tree_clf | pluss classic | 249.1 | 0.8791 | 0.8772 | test accuracy | same |
| tree_clf | matlab | 209.9 | 5.368 | 0.8794 | test accuracy |  |
| tree_clf | sklearn | 421.9 | 0.4595 | 0.8784 | test accuracy |  |
| tree_reg | pluss classic | 239.4 | 1.274 | 0.70285 | test R2 | differs |
| tree_reg | matlab | 655.3 | 4.678 | 0.72704 | test R2 |  |
| tree_reg | sklearn | 317.8 | 0.9209 | 0.70538 | test R2 |  |
| forest_clf | pluss classic | 1533 | 35.54 | 0.9502 | test accuracy | differs |
| forest_clf | matlab | 2.224e+04 | 248.8 | 0.9376 | test accuracy |  |
| forest_clf | sklearn n_jobs=-1 | 829 | 25.31 | 0.9476 | test accuracy |  |
| forest_clf | sklearn n_jobs=1 | 5124 | 44.56 | 0.9476 | test accuracy |  |
| forest_reg | pluss classic | 1720 | 61.26 | 0.90247 | test R2 | same |
| forest_reg | matlab | 1.14e+04 | 291.4 | 0.90284 | test R2 |  |
| forest_reg | sklearn n_jobs=-1 | 2864 | 40.89 | 0.90635 | test R2 |  |
| forest_reg | sklearn n_jobs=1 | 2.894e+04 | 283.8 | 0.90635 | test R2 |  |
| boost_clf | pluss classic | 3535 | 22.37 | 0.8938 | test accuracy | same |
| boost_clf | matlab | 1979 | 47.55 | 0.8892 | test accuracy |  |
| boost_clf | sklearn GradientBoosting | 2.017e+04 | 31.45 | 0.8938 | test accuracy |  |
| boost_clf | sklearn HistGradientBoosting | 4917 | 47.34 | 0.943 | test accuracy |  |
| boost_reg | pluss classic | 3516 | 12.47 | 0.95956 | test R2 | differs |
| boost_reg | matlab | 1705 | 25.2 | 0.97285 | test R2 |  |
| boost_reg | sklearn GradientBoosting | 1.308e+04 | 6.619 | 0.95956 | test R2 |  |
| boost_reg | sklearn HistGradientBoosting | 4156 | 25.28 | 0.98257 | test R2 |  |
| adaboost_clf | pluss classic | 1387 | 9.521 | 0.8076 | test accuracy | differs |
| adaboost_clf | matlab | 1507 | 29.49 | 0.9188 | test accuracy |  |
| adaboost_clf | sklearn | 2000 | 9.7 | 0.8032 | test accuracy |  |
| bagging_clf | pluss classic | 4264 | 18.22 | 0.9376 | test accuracy | same |
| bagging_clf | matlab | 3379 | 69.34 | 0.9332 | test accuracy |  |
| bagging_clf | sklearn n_jobs=-1 | 1940 | 33 | 0.934 | test accuracy |  |
| bagging_clf | sklearn n_jobs=1 | 1.319e+04 | 34.59 | 0.934 | test accuracy |  |
| knn_clf | pluss classic | 5.299 | 3575 | 0.9376 | test accuracy | same |
| knn_clf | matlab | 14.42 | 115.7 | 0.9376 | test accuracy |  |
| knn_clf | sklearn | 3.929 | 143.8 | 0.9376 | test accuracy |  |
| knn_reg | pluss classic | 4.189 | 3691 | 0.76058 | test R2 |  |
| knn_reg | sklearn | 3.923 | 142.8 | 0.76058 | test R2 |  |
| bayes_clf | pluss classic | 9.348 | 1.929 | 0.7978 | test accuracy | same |
| bayes_clf | matlab | 25.3 | 4.978 | 0.7978 | test accuracy |  |
| bayes_clf | sklearn | 3.982 | 0.7486 | 0.7978 | test accuracy |  |
| svm_clf | pluss classic | 51.58 | 25.93 | 0.963 | test accuracy | same |
| svm_clf | matlab | 35.15 | 2.433 | 0.966 | test accuracy |  |
| svm_clf | sklearn | 39.66 | 29.25 | 0.963 | test accuracy |  |
| kmeans | pluss classic | 1023 | 1.752 | 7.9646e+05 | inertia (lower is better) | same |
| kmeans | matlab | 91.78 | 7.675 | 7.9646e+05 | inertia (lower is better) |  |
| kmeans | sklearn | 61.54 | 1.11 | 7.9646e+05 | inertia (lower is better) |  |
| pca | pluss classic | 6.418 | 1.824 | 0.76498 | variance kept by 5 components | same |
| pca | matlab | 9.184 | 0.3474 | 0.76498 | variance kept by 5 components |  |
| pca | sklearn | 3.438 | 1.643 | 0.76498 | variance kept by 5 components |  |
| standard_scaler | pluss classic | 17.67 | 3.442 | 0 | max |diff| vs sklearn |  |
| standard_scaler | matlab | 2.997 | 2.976 | 0 | fit and transform are one call |  |
| standard_scaler | sklearn | 5.47 | 1.351 | 0 | max |diff| vs sklearn |  |
| minmax_scaler | pluss classic | 19.79 | 7.892 | 2.2204e-16 | max |diff| vs sklearn |  |
| minmax_scaler | matlab | 4.882 | 4.307 | 0 | fit and transform are one call |  |
| minmax_scaler | sklearn | 2.882 | 1.453 | 0 | max |diff| vs sklearn |  |
| robust_scaler | pluss classic | 172.4 | 5.455 | 1.4211e-14 | max |diff| vs sklearn |  |
| robust_scaler | sklearn | 25.13 | 1.342 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | pluss classic | 13.42 | 5.184 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | sklearn | 2.648 | 1.129 | 0 | max |diff| vs sklearn |  |
| quantile_map | pluss classic | 620.4 | 593.6 | 0.011909 | max |diff| vs sklearn |  |
| quantile_map | sklearn | 94.56 | 85.87 | 0 | max |diff| vs sklearn |  |
| power_map | pluss classic | 9764 | 55.44 | 0.069718 | max |diff| vs sklearn |  |
| power_map | sklearn | 551.7 | 16.08 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | pluss classic | 24.59 | 25.23 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | sklearn | 28.25 | 27.42 | 0 | max |diff| vs sklearn |  |

### Speed on the Apple laptop

Ratios are MATLAB time divided by pluss time (above 1 means pluss is faster); the machine was loaded, so read them as orders of magnitude.

- pluss is faster at fitting linear regression (32 times), logistic regression (12), regression tree (2.7), both forests (15 and 6.6), Gaussian Bayes (2.7), k-nearest neighbours (2.7) and PCA (1.4), and at predict for every case except k-nearest neighbours, the kernel machine and PCA.
- pluss is slower at: k-means fit (1.0 s against 92 ms, 11 times), gradient boosting fit (1.8 and 2.1 times), classification tree fit (1.2), bagging fit (1.3), the kernel machine (1.5 times fit, 11 times predict), k-nearest-neighbour predict (3.6 s against 116 ms, 31 times), PCA predict, and the scalers (1.5 to 6 times).

