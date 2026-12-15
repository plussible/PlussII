# classic models against MATLAB

The models and data of [CLASSIC_SKLEARN_BENCHMARKING.md](CLASSIC_SKLEARN_BENCHMARKING.md) fitted with MATLAB's Statistics and
Machine Learning Toolbox, shown beside the pluss classic and scikit-learn rows of that report's run (the classic engine was
being changed by another session while this was written, so the pluss rows are those of the earlier run, source revision
`3f9d40988`). The last column flags a pluss quality score more than 1 % (relative) from MATLAB's. Speed parity is not claimed.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-15 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, macOS 27.2.1 |
| Pluss build | `build_cpp_env`, Release (`-O3`), Apple clang 21.0.0, CPU only; pluss and scikit-learn/scipy/torch figures are those of the earlier report run on the same data |
| MATLAB | R2025b Update 4 (25.2.0.3150157), run headless with `matlab -batch`; Statistics and Machine Learning Toolbox 25.2; default thread count (10), no parallel pool |
| Load | Other sessions were using the machine; treat ratios near 1 as ties. MATLAB was run with nothing else of mine running. |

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

Raw output: [`classic_vs_matlab_darwin_arm64_2026-12-15.txt`](classic_vs_matlab_darwin_arm64_2026-12-15.txt).

## Results (milliseconds)

| case | library | fit ms | predict ms | quality | measure | vs MATLAB quality |
|---|---|---:|---:|---:|---|---|
| linear_reg | pluss classic | 1.621 | 0.2827 | 0.99917 | test R2 | same |
| linear_reg | matlab | 74.89 | 1.975 | 0.99917 | test R2 |  |
| linear_reg | sklearn | 7.992 | 0.06696 | 0.99917 | test R2 |  |
| logistic_clf | pluss classic | 10.03 | 0.3083 | 0.7682 | test accuracy | same |
| logistic_clf | matlab | 197.5 | 2.599 | 0.7682 | test accuracy |  |
| logistic_clf | sklearn | 14.69 | 0.101 | 0.7684 | test accuracy |  |
| tree_clf | pluss classic | 150.4 | 0.8531 | 0.8772 | test accuracy | same |
| tree_clf | matlab | 281.2 | 4.517 | 0.8794 | test accuracy |  |
| tree_clf | sklearn | 411.9 | 0.5151 | 0.8784 | test accuracy |  |
| tree_reg | pluss classic | 163.7 | 1.013 | 0.70285 | test R2 | differs |
| tree_reg | matlab | 682.6 | 5.089 | 0.72704 | test R2 |  |
| tree_reg | sklearn | 311.3 | 0.8631 | 0.70538 | test R2 |  |
| forest_clf | pluss classic | 1128 | 14.67 | 0.9502 | test accuracy | differs |
| forest_clf | matlab | 1.804e+04 | 235.2 | 0.9376 | test accuracy |  |
| forest_clf | sklearn n_jobs=-1 | 711.2 | 26.18 | 0.9476 | test accuracy |  |
| forest_clf | sklearn n_jobs=1 | 5037 | 42.61 | 0.9476 | test accuracy |  |
| forest_reg | pluss classic | 1337 | 21.49 | 0.90247 | test R2 | same |
| forest_reg | matlab | 1.387e+04 | 510.6 | 0.90284 | test R2 |  |
| forest_reg | sklearn n_jobs=-1 | 2661 | 24.97 | 0.90635 | test R2 |  |
| forest_reg | sklearn n_jobs=1 | 1.9e+04 | 103.7 | 0.90635 | test R2 |  |
| boost_clf | pluss classic | 1.425e+04 | 18.01 | 0.8772 | test accuracy | differs |
| boost_clf | matlab | 5276 | 87.22 | 0.8892 | test accuracy |  |
| boost_clf | sklearn GradientBoosting | 9848 | 5.709 | 0.8938 | test accuracy |  |
| boost_clf | sklearn HistGradientBoosting | 3112 | 20.87 | 0.943 | test accuracy |  |
| boost_reg | pluss classic | 1.69e+04 | 23.66 | 0.72133 | test R2 | differs |
| boost_reg | matlab | 4363 | 34.22 | 0.97285 | test R2 |  |
| boost_reg | sklearn GradientBoosting | 9567 | 6.245 | 0.95956 | test R2 |  |
| boost_reg | sklearn HistGradientBoosting | 3158 | 21.62 | 0.98257 | test R2 |  |
| adaboost_clf | pluss classic | 8278 | 7.754 | 0.952 | test accuracy | differs |
| adaboost_clf | matlab | 3513 | 47.93 | 0.9188 | test accuracy |  |
| adaboost_clf | sklearn | 1955 | 12.41 | 0.8032 | test accuracy |  |
| bagging_clf | pluss classic | 2251 | 8.105 | 0.9376 | test accuracy | same |
| bagging_clf | matlab | 1.118e+04 | 175.7 | 0.9332 | test accuracy |  |
| bagging_clf | sklearn n_jobs=-1 | 1868 | 38.67 | 0.934 | test accuracy |  |
| bagging_clf | sklearn n_jobs=1 | 1.269e+04 | 27.67 | 0.934 | test accuracy |  |
| knn_clf | pluss classic | 3.008 | 2024 | 0.9376 | test accuracy | same |
| knn_clf | matlab | 27.92 | 215.7 | 0.9376 | test accuracy |  |
| knn_clf | sklearn | 3.601 | 66.49 | 0.9376 | test accuracy |  |
| knn_reg | pluss classic | 1.626 | 2143 | 0.76058 | test R2 |  |
| knn_reg | sklearn | 2.88 | 66.56 | 0.76058 | test R2 |  |
| bayes_clf | pluss classic | 4.462 | 0.7653 | 0.7978 | test accuracy | same |
| bayes_clf | matlab | 44.37 | 5.685 | 0.7978 | test accuracy |  |
| bayes_clf | sklearn | 4.136 | 1.314 | 0.7978 | test accuracy |  |
| svm_clf | pluss classic | 36.05 | 20.12 | 0.963 | test accuracy | same |
| svm_clf | matlab | 39.79 | 8.399 | 0.966 | test accuracy |  |
| svm_clf | sklearn | 37.55 | 28.27 | 0.963 | test accuracy |  |
| kmeans | pluss classic | 534.2 | 1.558 | 7.9646e+05 | inertia (lower is better) | same |
| kmeans | matlab | 173 | 11.06 | 7.9646e+05 | inertia (lower is better) |  |
| kmeans | sklearn | 33.69 | 0.4694 | 7.9646e+05 | inertia (lower is better) |  |
| pca | pluss classic | 3.896 | 0.6465 | 0.76498 | variance kept by 5 components | same |
| pca | matlab | 14.18 | 0.4289 | 0.76498 | variance kept by 5 components |  |
| pca | sklearn | 1.112 | 0.6998 | 0.76498 | variance kept by 5 components |  |
| standard_scaler | pluss classic | 7.093 | 1.878 | 0 | max |diff| vs sklearn |  |
| standard_scaler | matlab | 5.625 | 7.649 | 0 | fit and transform are one call |  |
| standard_scaler | sklearn | 4.565 | 1.022 | 0 | max |diff| vs sklearn |  |
| minmax_scaler | pluss classic | 9.757 | 3.343 | 2.2204e-16 | max |diff| vs sklearn |  |
| minmax_scaler | matlab | 6.167 | 6.419 | 0 | fit and transform are one call |  |
| minmax_scaler | sklearn | 2.684 | 1.142 | 0 | max |diff| vs sklearn |  |
| robust_scaler | pluss classic | 138.1 | 1.723 | 1.4211e-14 | max |diff| vs sklearn |  |
| robust_scaler | sklearn | 20.48 | 1.144 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | pluss classic | 5.101 | 1.631 | 0 | max |diff| vs sklearn |  |
| maxabs_scaler | sklearn | 2.071 | 0.8462 | 0 | max |diff| vs sklearn |  |
| quantile_map | pluss classic | 519.5 | 473.7 | 0.011909 | max |diff| vs sklearn |  |
| quantile_map | sklearn | 87.84 | 75.81 | 0 | max |diff| vs sklearn |  |
| power_map | pluss classic | 4228 | 17.1 | 0.069718 | max |diff| vs sklearn |  |
| power_map | sklearn | 459.4 | 18.82 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | pluss classic | 15.09 | 15.08 | 0 | max |diff| vs sklearn |  |
| polynomial_lift | sklearn | 21.61 | 22 | 0 | max |diff| vs sklearn |  |

## Accuracy: where pluss differs from MATLAB

- **Gradient boosting regression:** R2 0.721 against MATLAB's 0.973 (and scikit-learn's 0.960): a real quality gap, not a tolerance matter. Classification: 0.877 against 0.889.
- **Regression tree:** R2 0.703 against 0.727 (scikit-learn 0.705); the two trees differ in their split and stopping defaults.
- **Random forest and AdaBoost classification:** pluss scores higher (0.950 against 0.938; 0.952 against 0.919); the learners are not the same configuration, so these are differences of method, not errors.
- Linear and logistic regression, trees (classification), forest regression, bagging, k-nearest neighbours, naive Bayes, the kernel machine (0.963 against 0.966), k-means (identical inertia) and PCA (identical variance kept) agree.

## Speed

- pluss is faster than MATLAB at fitting linear regression (46 times), logistic regression (20 times), both trees (1.9 and 4.2 times), forests (16 and 10 times), bagging (5 times), Gaussian Bayes (10 times), PCA fit (3.6 times), and every predict except k-nearest neighbours, the kernel machine and PCA.
- pluss is slower at: k-nearest-neighbour predict (2.0 s against 216 ms, 9.4 times), k-means fit (534 ms against 173 ms, 3.1 times), gradient boosting fit (2.7 and 3.9 times slower), AdaBoost fit (2.4 times), PCA predict (0.65 ms against 0.43 ms), the kernel machine's predict (20 ms against 8.4 ms), and the scalers (1.3 to 1.6 times).

## Not measured

MATLAB's `fitrknn` equivalent, tuning and cross-validation, parallel pools, sparse data, isolation forest, and the preprocessing
transforms with no direct MATLAB function (robust, max-abs, quantile, power, polynomial).
