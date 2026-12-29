# What lymph costs over classic

`pluss::ai::lymph` takes a DataFrame and calls `pluss::ai::classic` underneath. The [lymph report](LYMPH_REPORT.md)
shows the two return the same numbers. This page measures what the wrapper costs in time: for the same model on the same rows,
how much longer does `Model::learn_` and `Model::infer` on a DataFrame take than the classic estimator on a matrix?

## Set-up

| | |
|---|---|
| Date | 2026-12-28, source revision `1863a152f` |
| Machine | A university-cluster compute node used exclusively by this job: two Intel Xeon Gold 5320, 52 cores (one thread each), Rocky Linux 8.10, CPU only. Nothing else ran on the node, so the times carry no noise from other work. |
| Build | `pluss` release profile, GCC 13.3.0, x86-64 |
| Data | 20 Float64 feature columns of standard normal values; the target is a linear combination of three columns plus noise (thresholded at 0 for the classifiers). Training rows: 1 000, 5 000 or 20 000. Test rows: a quarter of the training rows. |
| Models | The lymph factory's default model; the classic estimator is built from the same model description, so both sides fit the same thing. |
| Classic side | `make_classifier` / `make_regressor`, then `learn` on a matrix batch and `infer` on a matrix. |
| Lymph side | `Model::clone`, then `learn_(DataFrame, Series)` and `infer(DataFrame)`. The DataFrame already exists; building it is timed separately (last column). |
| Timing | One warm-up call each, then 15 repetitions (7 at 20 000 rows). The two sides alternate inside every repetition so drift in clocks and caches lands on both. Each cell is the median of its repetitions. |
| Check | Before a row is printed the two predictions are compared; every row below reads `yes`, so no time is reported for a pair that disagrees. |

Larger sizes are left out for models whose cost grows faster than linearly in the rows: the gradient-boosting classifier stops at
5 000 rows and the kernel machine at 5 000.

## Results

All times are milliseconds. "Overhead" is lymph minus classic; a negative value is the spread between repetitions, not a speed-up.

| model | rows | classic fit ms | lymph fit ms | fit overhead ms | classic predict ms | lymph predict ms | predict overhead ms | frame build ms | same predictions |
|---|---|---|---|---|---|---|---|---|---|
| linear_regression | 1000 | 0.866 | 1.208 | +0.342 | 0.040 | 0.198 | +0.158 | 0.077 | yes |
| logistic_regression | 1000 | 8.677 | 9.053 | +0.376 | 0.064 | 0.221 | +0.158 | 0.081 | yes |
| decision_tree_classifier | 1000 | 8.555 | 8.762 | +0.207 | 0.083 | 0.239 | +0.156 | 0.079 | yes |
| decision_tree_regressor | 1000 | 10.948 | 11.266 | +0.318 | 0.084 | 0.240 | +0.156 | 0.077 | yes |
| gaussian_nb_classifier | 1000 | 0.581 | 0.908 | +0.327 | 0.127 | 0.286 | +0.158 | 0.079 | yes |
| gradient_boost_classifier | 1000 | 441.218 | 440.712 | -0.506 | 4.550 | 4.775 | +0.225 | 0.080 | yes |
| knn_classifier | 1000 | 0.428 | 0.762 | +0.334 | 6.681 | 6.837 | +0.156 | 0.079 | yes |
| svm_classifier | 1000 | 68.160 | 68.477 | +0.317 | 8.420 | 8.599 | +0.179 | 0.079 | yes |
| linear_regression | 5000 | 4.165 | 5.254 | +1.089 | 0.142 | 0.493 | +0.350 | 0.185 | yes |
| logistic_regression | 5000 | 36.479 | 37.540 | +1.061 | 0.189 | 0.552 | +0.363 | 0.185 | yes |
| decision_tree_classifier | 5000 | 35.184 | 36.454 | +1.271 | 0.248 | 0.615 | +0.368 | 0.187 | yes |
| decision_tree_regressor | 5000 | 56.683 | 57.985 | +1.302 | 0.387 | 0.770 | +0.382 | 0.187 | yes |
| gaussian_nb_classifier | 5000 | 2.604 | 3.719 | +1.115 | 0.397 | 0.760 | +0.363 | 0.185 | yes |
| gradient_boost_classifier | 5000 | 672.151 | 667.455 | -4.696 | 6.680 | 6.693 | +0.012 | 0.185 | yes |
| knn_classifier | 5000 | 1.753 | 2.879 | +1.126 | 151.243 | 151.060 | -0.184 | 0.185 | yes |
| svm_classifier | 5000 | 2034.931 | 2035.511 | +0.580 | 208.129 | 208.893 | +0.764 | 0.186 | yes |
| linear_regression | 20000 | 20.439 | 27.007 | +6.568 | 0.650 | 1.951 | +1.301 | 1.029 | yes |
| logistic_regression | 20000 | 176.332 | 182.917 | +6.585 | 0.748 | 2.131 | +1.383 | 1.030 | yes |
| decision_tree_classifier | 20000 | 131.751 | 139.282 | +7.531 | 1.060 | 2.320 | +1.260 | 1.033 | yes |
| decision_tree_regressor | 20000 | 237.065 | 244.485 | +7.420 | 2.112 | 3.218 | +1.106 | 1.055 | yes |
| gaussian_nb_classifier | 20000 | 5.918 | 11.986 | +6.068 | 1.640 | 2.973 | +1.333 | 1.028 | yes |
| knn_classifier | 20000 | 4.528 | 11.203 | +6.675 | 3105.450 | 3098.637 | -6.813 | 1.039 | yes |

Raw output: [`lymph_overhead_linux_x86_64_2026-12-28.txt`](../../PlussAI/benchmarks/lymph_overhead_linux_x86_64_2026-12-28.txt).

## Reading the table

- **The overhead is a conversion cost, and it does not depend on the model.** At each size the fit overhead is the same for every
  model that reads the same features: about 0.3 ms at 1 000 rows, 1.1 ms at 5 000 and 6.1 to 7.5 ms at 20 000, which is about 0.33 µs per
  training row of 20 columns, or 16 ns per cell. Prediction costs the same per test row (0.16 ms, 0.36 ms and 1.1 to 1.4 ms for 250,
  1 250 and 5 000 test rows). The work is lymph gathering the named columns into one matrix and putting predictions back on the
  rows they belong to.
- **It grows with rows × columns, not with the model.** The cost of a model grows with the model; the conversion does not. So the
  share falls as the model gets heavier: a linear regression at 20 000 rows takes 20.4 ms in classic and 27.0 ms through lymph, a
  decision tree 132 ms against 139 ms (5.7%), and a boosted ensemble at 5 000 rows 672 ms against 667 ms (the difference is below the repetition-to-repetition spread).
- **Where it shows.** Only for models that fit in a few milliseconds, such as linear regression, Gaussian Bayes and k-nearest
  neighbours' fit. There lymph is up to 2.5 times classic in this table (k-nearest neighbours' fit at 20 000 rows: 4.5 ms against 11.2 ms), an absolute difference of 6 to 7 ms at 20 000 rows. If you
  fit thousands of such models on small frames, call classic directly with a matrix.
- **Building the frame is not in the lymph columns.** Turning a feature matrix into a DataFrame costs the last column (0.08 ms
  at 1 000 rows, 1.0 ms at 20 000). A pipeline that already holds a DataFrame does not pay it.
- **Each fit repetition starts from a fresh clone of the model**, so the fit columns are the cost of a first fit.

## What was not measured

- Cross-validation, tuning and search through lymph against the same loops written by hand in classic.
- Prep stages and column routes (their classic counterparts are covered by the [differential tests](LYMPH_REPORT.md)).
- DataFrames with categorical or missing values, whose encoding adds work that has no classic counterpart.
- Float32 and the Apple GPU.

## Reproduce

```bash
tool/pluss run --target plussai_lymph_overhead_bench --release --build-dir <a build folder> -- 1000 5000 20000
```

On the cluster it was built with `--without x11` and the system GCC 13.3.0 (the conda-forge compiler's older C library lacks `explicit_bzero`, which the dependency pack's Arrow needs at link time).

The program is [`lymph_overhead_bench.cpp`](../../PlussAI/benchmarks/lymph_overhead_bench.cpp); the sizes are its arguments.
Reports are dated measurements on one machine, not parity claims. Rerun the command before quoting it.
