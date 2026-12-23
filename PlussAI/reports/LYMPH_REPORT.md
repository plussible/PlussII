# lymph: is it accurate?

`pluss::ai::lymph` is the DataFrame-level interface: you hand it a frame with named columns, and it prepares the features,
trains a model, predicts, scores, validates and tunes. Under the hood it delegates the numerical work to
`pluss::ai::classic`. That delegation is the risk this report examines: lymph could get a number wrong *without* classic
being wrong, by passing the wrong option, keeping rows in the wrong order, or leaking test rows into training.

So the audit asks one question over and over: **if I do by hand what lymph says it does, and call classic directly, do I get
exactly the same numbers?** Any difference is a bug in lymph (a bookkeeping or option-mapping bug), and each one found was
fixed and given a regression test.

Companion report: [classic against scikit-learn](CLASSIC_VS_SKLEARN.md), which shows that classic itself matches
scikit-learn.

## How the tests work

Three kinds of test, all in [`Lymph/test/`](../Lymph/test/), all run with `pluss test`:

| kind | what it does | what "pass" means |
|---|---|---|
| **Differential test against classic** | Runs a lymph feature, then reproduces it by hand: takes the exact rows lymph used (for example each cross-validation fold's train and test indices), fits classic on them, scores the test rows. | The two agree **bit for bit** (predictions, probabilities, fitted parameters, matrices); scores that are means over folds agree to 1e-12. |
| **Comparison with scikit-learn** | Reference values were computed once with numpy and scikit-learn on fixed arrays and pasted into the test, so it needs no Python to run. | Equal to a tolerance of 1e-12, or equal to the documented convention where the two libraries differ on purpose (listed below). |
| **Awkward-input and knob sweeps** | Single class, tiny data, duplicate columns, string labels, categorical features, missing values, shuffled rows, every training option and default. | Same as above, plus: a clear `pluss::Error` where the input cannot work. |

## What was tested

| area | test program | lymph feature against what | agrees |
|---|---|---|---|
| Every model factory (linear, tree, ensemble, neighbour, kernel, Bayes, clustering, decomposition, detection) | `lymph_classic_delegation_test` | The classic estimator built from the factory's own spec; a second block checks each factory sets the knobs its name promises | bit for bit |
| DataFrame path and options | `lymph_classic_frame_path_test` | Row order, class and column order, categorical codes, seeds and every training option, against a direct batch call | bit for bit |
| Prep stages and column routes | `lymph_classic_prep_test` | A classic flow built with the same stages and the feature indices the route should resolve to; target and weight-of-evidence encoders against the published formulas | bit for bit |
| Splits and cross-validation | `lymph_classic_validation_test` | Each fold refitted by hand; fold sizes and stratification against scikit-learn's splitter rules; a target encoder fitted per fold from training rows only | bit for bit |
| Awkward inputs | `lymph_classic_awkward_inputs_test` | Single class, tiny data, duplicate columns, string labels, categorical features, imputed missing values, shuffled rows | bit for bit |
| Model selection: `compare`, `tune_specs`, grid and random `search` | `lymph_classic_selection_test`, `lymph_classic_tune_test` | Every trial's per-fold metrics recomputed from the fold indices; best/rank order; refits of the top and bottom candidates; custom scorers | bit for bit; objective means to 1e-12 |
| Workflow `Policy`, save, load, clone | `lymph_classic_workflow_test` | A bare model on the frame the policy would hand it; round trips of 6 supervised models, a workflow with its policy, and 4 transformers | bit for bit |
| Permutation importance and recursive feature elimination | `lymph_classic_features_test` | The permutations rebuilt from the same seed rule; selected indices, ranking and final model | exactly |
| Time-series, grouped, repeated and stratified splits | `lymph_classic_splits_test` | scikit-learn's stated split rules (5 time-series configurations, group folds, repeats) | exactly |
| Online, sparse and semi-supervised models, clustering, PCA, detectors | `lymph_classic_models_test` | The core pieces run by hand; k-means centres against cluster means; PCA mean, variances and coordinates | bit for bit |
| Sparse models (binary, multiclass, regression) | `lymph_classic_sparse_test` | The dense linear classifier and regressor on the same rows, over intercept on and off and four penalty strengths; every binary metric, multiclass metrics, regression metrics; cross-validation folds refitted by hand | coefficients to 1e-7, predictions and labels exactly |
| Model builder (registry and `benchmark`) | `lymph_classic_builder_test` | `selection::compare` on the held models for all three `benchmark` overloads (names, folds, objectives, ranks, winner); `best` and `worst` against classic fitted on every row; registry bookkeeping and refusals | bit for bit |
| Workflow branches and routes | `lymph_classic_workflow_routes_test` | A classic flow built with `add_column_stage`, the same stages added through `Model::append`, `on`, `branch().route()`, predicate routes and `make(branch specs)`; branch bookkeeping, `with()`, option refusals, the rows a `Policy` keeps | bit for bit |
| Metrics | `lymph_metrics_sklearn_test` | scikit-learn on fixed arrays: binary, three-class and regression metrics, per-class tables, summaries | 1e-12 |
| Feature selection | `lymph_feature_select_sklearn_test` | scikit-learn's `f_classif`, `f_regression`, `SelectKBest` and `VarianceThreshold` on a fixed array | 1e-12 |
| Platform compute | `lymph_compute_test` | Float32 training on the Apple GPU against the CPU Float64 model | within 1e-3 |

All of these pass. Together with the existing tests for lymph, `nodej`, metrics and ice, the run is **69 of 69 passing**.

## Metrics checked against scikit-learn

Binary: accuracy, balanced accuracy, precision, recall, F1, ROC AUC, average precision, log loss, Brier, Cohen kappa, MCC,
geometric mean, Gini. Multiclass: accuracy, balanced accuracy, macro precision, recall and F1, one-vs-rest ROC AUC, log
loss, Brier, Cohen kappa, MCC, confusion-matrix layout. Per-class precision, recall, F1 and support; macro, micro and
weighted summaries; quantile loss at 0.8; R2 for a constant truth. Every value matches to 1e-12 once the conventions below
are applied.

## Feature selection checked against scikit-learn

| lymph | scikit-learn | result |
|---|---|---|
| F-score, two classes | `f_classif` | scores equal column by column |
| F-score, three classes | `f_classif` | scores equal |
| Regression F-score | `f_regression` | scores equal; the signal columns rank first |
| `pick_features` with `top_k` | `SelectKBest(k)` | same columns chosen |
| `variance_prune` | `VarianceThreshold` | per-column variances equal; only the constant column dropped; a floor of 1.1 behaves the same |

## Bugs found by the audit, all fixed

Each row has a regression test that fails on the old code.

| # | what was wrong | effect | fixed in |
|---|---|---|---|
| 1 | `QuantileLoss` was missing from the regression metrics and from `assess` | the metric could not be requested | round 1 |
| 2 | A route's `with_remainder(Drop)` was ignored on the `Model::append` path | unrouted columns leaked into the model | round 1 |
| 3 | Routes read dropped Note (text) columns | a route could try to use columns the policy had removed | round 1 |
| 4 | A candidate whose objective was NaN could be chosen as the best in `compare` and in `Search` | the "best" model was a failed trial | round 2 |
| 5 | Grid points varied the *first* axis fastest, while the documentation said the last | trial order differed from the documented order (docs regenerated from real runs) | round 2 |
| 6 | `Policy` row rejection used a label-aligned filter | on a frame that had already been filtered or reordered, extra rows were silently dropped | round 2 |
| 7 | `permutation_importance` and `rfe` scored RocAuc, LogLoss and Brier from hard labels | importances for score-based objectives were wrong | round 2 |
| 8 | `timeseries_split(frame, time_feature)` returned indices into the time-sorted copy | the indices named different rows than the caller's | round 2 |
| 9 | `OnlineLinearClassifier()` threw on default construction | the default object was unusable | round 2 |
| 10 | `semi::run` wrote pseudo-labels into the caller's label array; multiclass confidence applied softmax to probabilities | caller data changed; no row passed the confidence threshold | round 2 |
| 11 | An isolation detector could not be cloned, saved or loaded, and its threshold was NaN | no persistence for that model | round 2 |
| 12 | R2 for a constant truth used two inconsistent formulas (always 0 in one, inverted in the other) | disagreed with scikit-learn | round 2 |
| 13 | `tune`, `sweep` and `probe` failed when the objective (for example log loss) was not among the metrics being assessed | every trial NaN, then "best_index out of range" | round 2 |
| 14 | No public way to turn predicted class codes back into text labels | string-label users could not read predictions | round 2: `Model::categories` and `Model::decode` added |
| 15 | The platform-compute test expected an error where Apple GPU training now works | stale expectation | round 2: it now trains on the GPU and checks the numbers |
| 16 | The sparse linear models used full-batch gradient descent at a fixed rate and ignored `objective`, `fit_intercept` and the L1, elastic-net and hinge options; their L2 strength was scaled differently from the dense fit; labels came back as 0/1 `Float64`; their metrics were a separate hand-written set | a sparse fit agreed with the dense fit only above 97%, an option could silently do nothing, and a large penalty could diverge | round 3: Newton steps solved by conjugate gradients reach the dense optimum; unsupported options are refused with `not_implemented`; original labels and dtype are kept; metrics are the dense ones |
| 17 | Binary precision, recall, F1, geometric mean and balance quality from hard labels were the mean over both classes, so `Sensitivity` and `Specificity` came out identical, and `classification_metrics(labels)` disagreed with `classifier.assess` | a binary Sensitivity could not be told from Specificity | round 3: with exactly two classes these are the positive class's values (class 0's recall for Specificity); three or more classes keep the macro average |
| 18 | `Builder::best()` and `worst()` kept returning the result of an earlier `benchmark` after `inject`, `eject` or a mutable `get` | a "best" model the builder no longer held, or one that had since been changed | round 3: any of those discards the remembered result, so `best()` is refused until `benchmark` runs again |
| 19 | `Builder::inject(unordered_map)` registered in the map's own, unspecified, order | `names()`, `benchmark` order and tie-breaks varied between runs and platforms | round 3: registered in key order |
| 20 | `workflow::make` accepted `schedule = Adaptive` and `cache = Stage`, which nothing implements | an option that looked active did nothing | round 3: refused with a `pluss::Error` |
| 21 | A `Policy` that rejects rows made a workflow's output shorter than its input with no way to tell which rows were kept | predictions could not be matched back to rows | round 3: `Policy::kept(frame)` returns the kept row positions |

## Conventions that differ from scikit-learn

These are choices, not errors. Each is checked in the test against the stated convention.

| topic | lymph / classic | scikit-learn | how to get the other |
|---|---|---|---|
| Multiclass Brier | summed squared error over class columns | binary only | none needed |
| R2 for a constant truth | 1 for an exact fit, 0 otherwise | the same | none needed |
| `pick_features` with a fraction | rounds up (0.34 of 6 columns keeps 3) | not applicable | pass `top_k` |
| `infer_scores` | a probability for most models, a raw margin for boosting | `predict_proba` vs `decision_function` | read the family's documentation |
| Online model `seen_samples` | counts the rows of every gradient step | not applicable | by design |
| `Policy` row rejection | also shrinks inference output (rejected rows get no prediction); `Policy::kept(frame)` gives the original row of every prediction | not applicable | `kept` |

## Honest limits

- **Sparse input** reaches the dense optimum: coefficients agree to 1e-7 and predictions, labels and metrics agree exactly on
  the test data. The solver is iterative, so the last digits can differ from the dense factorisation.
- **Speed overhead** of lymph over classic is measured in [its own report](../../Benchmarks/PlussAI/LYMPH_OVERHEAD_BENCHMARKING.md): a
  conversion cost of about 0.13 µs per row of 20 columns that does not depend on the model. The builder and the workflow
  branches and routes are covered by the tests listed above.
- **Recorded but inactive:** `WorkflowOptions::workers` is stored and validated; results never depend on it, and no work is
  spread over workers yet.
- **Not covered here:** CUDA. The Apple GPU path is checked only for the linear model in `lymph_compute_test`.
- The audit proves lymph agrees with classic and with the stated scikit-learn conventions on the inputs tested. It does not
  prove every possible input.

## Reproduce

```bash
python3 tools/bootstrap_pluss.py                 # builds tool/pluss
tool/pluss test lymph metrics nodej_ -k --build-dir <a build folder>
```
