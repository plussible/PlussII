# What lymph costs over classic

`pluss::ai::lymph` takes a DataFrame and calls `pluss::ai::classic` underneath. The [lymph report](../../PlussAI/reports/LYMPH_REPORT.md)
shows the two return the same numbers. This page measures what the wrapper costs in time: for the same model on the same rows,
how much longer does `Model::learn_` and `Model::infer` on a DataFrame take than the classic estimator on a matrix?

## Set-up

| | |
|---|---|
| Date | 2026-12-21 |
| Machine | Apple M1 Pro, 10 cores, 16 GB, CPU only |
| Build | `pluss` release profile |
| Data | 20 Float64 feature columns of standard normal values; the target is a linear combination of three columns plus noise (thresholded at 0 for the classifiers). Training rows: 1 000, 5 000 or 20 000. Test rows: a quarter of the training rows. |
| Models | The lymph factory's default model; the classic estimator is built from the same model description, so both sides fit the same thing. |
| Classic side | `make_classifier` / `make_regressor`, then `learn` on a matrix batch and `infer` on a matrix. |
| Lymph side | `Model::clone`, then `learn_(DataFrame, Series)` and `infer(DataFrame)`. The DataFrame already exists; building it is timed separately (last column). |
| Timing | One warm-up call each, then 15 repetitions (7 at 20 000 rows). The two sides alternate inside every repetition so drift in clocks and caches lands on both. Each cell is the median of its repetitions. |
| Check | Before a row is printed the two predictions are compared; every row below reads `yes`, so no time is reported for a pair that disagrees. |

Larger sizes are left out for models whose cost grows faster than linearly in the rows: the gradient-boosting classifier stops at
5 000 rows and the kernel machine at 5 000.

## Results

All times are milliseconds. "Overhead" is lymph minus classic; a negative value is noise, not a speed-up.

| model | rows | classic fit ms | lymph fit ms | fit overhead ms | classic predict ms | lymph predict ms | predict overhead ms | frame build ms | same predictions |
|---|---|---|---|---|---|---|---|---|---|
| linear_regression | 1000 | 0.140 | 0.338 | +0.199 | 0.018 | 0.109 | +0.091 | 0.046 | yes |
| logistic_regression | 1000 | 1.681 | 1.922 | +0.241 | 0.035 | 0.129 | +0.094 | 0.046 | yes |
| decision_tree_classifier | 1000 | 5.270 | 5.446 | +0.175 | 0.054 | 0.141 | +0.087 | 0.047 | yes |
| decision_tree_regressor | 1000 | 7.200 | 7.456 | +0.257 | 0.062 | 0.168 | +0.106 | 0.049 | yes |
| gaussian_nb_classifier | 1000 | 0.330 | 0.524 | +0.195 | 0.084 | 0.176 | +0.091 | 0.048 | yes |
| gradient_boost_classifier | 1000 | 286.274 | 285.596 | -0.678 | 2.618 | 2.741 | +0.123 | 0.049 | yes |
| knn_classifier | 1000 | 0.240 | 0.439 | +0.199 | 4.867 | 5.003 | +0.135 | 0.047 | yes |
| svm_classifier | 1000 | 7.891 | 7.958 | +0.067 | 2.584 | 2.648 | +0.064 | 0.045 | yes |
| linear_regression | 5000 | 0.518 | 1.221 | +0.702 | 0.076 | 0.296 | +0.220 | 0.135 | yes |
| logistic_regression | 5000 | 5.203 | 5.965 | +0.763 | 0.095 | 0.334 | +0.239 | 0.134 | yes |
| decision_tree_classifier | 5000 | 22.369 | 23.061 | +0.692 | 0.181 | 0.421 | +0.240 | 0.133 | yes |
| decision_tree_regressor | 5000 | 37.914 | 38.624 | +0.710 | 0.288 | 0.517 | +0.229 | 0.139 | yes |
| gaussian_nb_classifier | 5000 | 1.336 | 2.035 | +0.700 | 0.232 | 0.453 | +0.221 | 0.136 | yes |
| gradient_boost_classifier | 5000 | 486.415 | 492.306 | +5.890 | 3.479 | 3.719 | +0.240 | 0.138 | yes |
| knn_classifier | 5000 | 0.956 | 1.660 | +0.705 | 126.254 | 126.725 | +0.471 | 0.133 | yes |
| svm_classifier | 5000 | 261.293 | 259.212 | -2.081 | 64.725 | 64.718 | -0.007 | 0.131 | yes |
| linear_regression | 20000 | 1.711 | 4.390 | +2.679 | 0.286 | 0.965 | +0.678 | 0.403 | yes |
| logistic_regression | 20000 | 16.923 | 19.589 | +2.666 | 0.317 | 0.992 | +0.675 | 0.419 | yes |
| decision_tree_classifier | 20000 | 101.207 | 97.519 | -3.687 | 0.669 | 1.350 | +0.681 | 0.473 | yes |
| decision_tree_regressor | 20000 | 163.671 | 165.866 | +2.196 | 1.088 | 1.822 | +0.734 | 0.447 | yes |
| gaussian_nb_classifier | 20000 | 3.483 | 5.988 | +2.505 | 0.792 | 1.490 | +0.699 | 0.424 | yes |
| knn_classifier | 20000 | 2.587 | 5.139 | +2.552 | 2104.734 | 2099.535 | -5.200 | 0.466 | yes |

## Reading the table

- **The overhead is a conversion cost, and it does not depend on the model.** At each size the fit overhead is the same for every
  model that reads the same features: about 0.2 ms at 1 000 rows, 0.7 ms at 5 000 and 2.6 ms at 20 000, which is about 0.13 µs per
  training row of 20 columns, or 6.5 ns per cell. Prediction costs the same per test row (0.09 ms, 0.23 ms and 0.69 ms for 250,
  1 250 and 5 000 test rows). The work is lymph gathering the named columns into one matrix and putting predictions back on the
  rows they belong to.
- **It grows with rows × columns, not with the model.** The cost of a model grows with the model; the conversion does not. So the
  share falls as the model gets heavier: a linear regression at 20 000 rows takes 1.7 ms in classic and 4.4 ms through lymph, a
  decision tree 101 ms against 98 ms (inside the noise), and a boosted ensemble at 5 000 rows 486 ms against 492 ms (1%).
- **Where it shows.** Only for models that fit in a few milliseconds, such as linear regression, Gaussian Bayes and k-nearest
  neighbours' fit. There lymph is up to 2.6 times classic in this table, an absolute difference of 2.7 ms at 20 000 rows. If you
  fit thousands of such models on small frames, call classic directly with a matrix.
- **Building the frame is not in the lymph columns.** Turning a feature matrix into a DataFrame costs the last column (0.05 ms
  at 1 000 rows, 0.4 ms at 20 000). A pipeline that already holds a DataFrame does not pay it.
- **Each fit repetition starts from a fresh clone of the model**, so the fit columns are the cost of a first fit.

## What was not measured

- Cross-validation, tuning and search through lymph against the same loops written by hand in classic.
- Prep stages and column routes (their classic counterparts are covered by the [differential tests](../../PlussAI/reports/LYMPH_REPORT.md)).
- DataFrames with categorical or missing values, whose encoding adds work that has no classic counterpart.
- Float32 and the Apple GPU.

## Reproduce

```bash
tool/pluss run --target plussai_lymph_overhead_bench --release --build-dir <a build folder> -- 1000 5000 20000
```

The program is [`lymph_overhead_bench.cpp`](../../PlussAI/benchmarks/lymph_overhead_bench.cpp); the sizes are its arguments.
Reports are dated measurements on one machine, not parity claims. Rerun the command before quoting it.
