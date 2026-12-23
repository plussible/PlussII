# classic models against MATLAB

The models and data of [CLASSIC_SKLEARN_BENCHMARKING.md](CLASSIC_SKLEARN_BENCHMARKING.md) fitted with MATLAB's Statistics and
Machine Learning Toolbox, re-run together with the pluss classic and scikit-learn rows on the same data, after the gradient-boosting and AdaBoost
changes (source revision `200d20d42` and later). The last column flags a pluss quality score more than 1 % (relative) from MATLAB's. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Pluss build | `build_cpp_env`, Release (`-O3`), Apple clang 21.0.0, CPU only; pluss, scikit-learn and MATLAB were all re-run in one session on the same data |
| MATLAB | R2025b Update 4 (25.2.0.3150157), run headless with `matlab -batch`; Statistics and Machine Learning Toolbox 25.2; default thread count (10), no parallel pool |
| Load | Other sessions were using the machine (load average about 11 on 10 cores during the run), so every time here is inflated and noisy; treat ratios within 2 times as ties, and k-means fit in particular was slowed most. |

## Reproduce

```bash
export PATH=<cpp_env prefix>/bin:$PATH  # the cpp_env conda environment, first on PATH
tools/build_benchmark.sh PlussAI/benchmarks/classic_bench.cpp build_cpp_env/classic_bench
python3 -W ignore PlussAI/benchmarks/classic_vs_sklearn.py build_cpp_env/classic_bench --work /tmp/classic_data --json /tmp/classic.json
python3 PlussAI/benchmarks/classic_vs_matlab.py /tmp/classic.json /tmp/classic_data
```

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

## Accuracy: where pluss differs from MATLAB

- **Gradient boosting:** classification 0.894 against MATLAB's 0.889 (scikit-learn 0.894); regression R2 0.960 against MATLAB's 0.973 (scikit-learn 0.960), a 1.3 % gap that matches scikit-learn's own gradient boosting, which uses the same depth-3 trees; MATLAB's LSBoost uses different tree settings.
- **AdaBoost classification:** 0.808 against MATLAB's 0.919 (scikit-learn 0.803): pluss agrees with scikit-learn's stumps; MATLAB's AdaBoostM1 grows deeper trees by default.
- **Regression tree:** R2 0.703 against 0.727 (scikit-learn 0.705); the two trees differ in their split and stopping defaults.
- **Random forest classification:** pluss scores higher (0.950 against 0.938); the learners are not the same configuration, so this is a difference of method, not an error.
- Linear and logistic regression, classification trees, forest regression, bagging, k-nearest neighbours, naive Bayes, the kernel machine (0.963 against 0.966), k-means (identical inertia) and PCA (identical variance kept) agree.

## Speed

Ratios are MATLAB time divided by pluss time (above 1 means pluss is faster); the machine was loaded, so read them as orders of magnitude.

- pluss is faster at fitting linear regression (32 times), logistic regression (12), regression tree (2.7), both forests (15 and 6.6), Gaussian Bayes (2.7), k-nearest neighbours (2.7) and PCA (1.4), and at predict for every case except k-nearest neighbours, the kernel machine and PCA.
- pluss is slower at: k-means fit (1.0 s against 92 ms, 11 times), gradient boosting fit (1.8 and 2.1 times), classification tree fit (1.2), bagging fit (1.3), the kernel machine (1.5 times fit, 11 times predict), k-nearest-neighbour predict (3.6 s against 116 ms, 31 times), PCA predict, and the scalers (1.5 to 6 times).

## Not measured

MATLAB's `fitrknn` equivalent, tuning and cross-validation, parallel pools, sparse data, isolation forest, and the preprocessing
transforms with no direct MATLAB function (robust, max-abs, quantile, power, polynomial).
