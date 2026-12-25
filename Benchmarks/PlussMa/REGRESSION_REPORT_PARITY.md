# Classification and regression reports: accuracy against scikit-learn, SciPy and statsmodels

This report asks whether the numbers that `classification::report`, `ols_report` and `glm_report` give are the numbers that the established libraries give for the same data. It does not time anything.

## What was compared

The cases are fixed random data, the same as in the reference tests next to the sources (`classification_reference_test.cpp` and `regression_report_reference_test.cpp`): classification with 2, 3 and 4 classes (60, 45 and 90 rows); least squares on 30 rows and weighted least squares on 25 rows; a Poisson model on 40 rows and a binomial model on 60 rows. The program [`regression_report_parity.cpp`](../../PlussMa/benchmarks/regression_report_parity.cpp) runs the reports on the cases and the script [`regression_report_parity.py`](../../PlussMa/benchmarks/regression_report_parity.py) computes the reference values and writes this page.

A quantity is compared value by value. The difference of a pair is the absolute difference divided by the larger of 1 and the size of the reference value, and the table shows the largest difference over all values of the quantity. A weighted fit has no counterpart for influence in statsmodels (its influence class does not weight the hat matrix), so those values are compared with the definitions worked out on the weighted rows.

Reference libraries: scikit-learn 1.8.0, SciPy 1.17.1, statsmodels 0.14.6, numpy 2.4.3, Python 3.12.9 on Darwin arm64.

1192 values were compared and the largest difference of any of them is 4.8e-07.

**Table 1. Accuracy: classification report against scikit-learn, SciPy and statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `confusion` | scikit-learn | 29 | 0 |
| `precision` | scikit-learn | 9 | 0 |
| `recall` | scikit-learn | 9 | 0 |
| `f1` | scikit-learn | 9 | 0 |
| `jaccard` | scikit-learn | 9 | 0 |
| `auc` | scikit-learn | 9 | 1.1e-16 |
| `average_precision` | scikit-learn | 9 | 2.2e-16 |
| `class_brier` | scikit-learn | 9 | 5.6e-17 |
| `ks` | scikit-learn (ROC curve) | 9 | 0 |
| `specificity` | counts from the confusion matrix | 9 | 0 |
| `npv` | counts from the confusion matrix | 9 | 0 |
| `fisher_p_value` | SciPy | 9 | 2.0e-16 |
| `recall_lower` | SciPy (Wilson interval) | 9 | 1.1e-16 |
| `recall_upper` | SciPy (Wilson interval) | 9 | 2.2e-16 |
| `class_mcc` | scikit-learn | 9 | 0 |
| `accuracy` | scikit-learn | 3 | 0 |
| `accuracy_lower` | SciPy (Wilson interval) | 3 | 0 |
| `accuracy_upper` | SciPy (Wilson interval) | 3 | 0 |
| `accuracy_p_value` | SciPy (exact binomial) | 3 | 5.0e-16 |
| `balanced_accuracy` | scikit-learn | 3 | 0 |
| `mcc` | scikit-learn | 3 | 0 |
| `kappa` | scikit-learn | 3 | 2.2e-16 |
| `kappa_quadratic` | scikit-learn | 3 | 1.1e-16 |
| `kappa_std_error` | statsmodels | 3 | 1.4e-17 |
| `kappa_z` | statsmodels standard error | 3 | 7.4e-16 |
| `kappa_p_value` | SciPy | 3 | 9.0e-20 |
| `top_k_accuracy` | scikit-learn | 3 | 0 |
| `log_loss` | scikit-learn | 3 | 2.1e-16 |
| `brier` | scikit-learn | 3 | 2.2e-16 |
| `macro_auc` | scikit-learn | 3 | 0 |
| `hand_till_auc` | scikit-learn | 3 | 1.1e-16 |
| `expected_calibration_error` | definition | 3 | 5.6e-17 |
| `macro_f1` | scikit-learn | 3 | 0 |
| `weighted_f1` | scikit-learn | 3 | 1.1e-16 |
| chi-square test of independence | SciPy | 9 | 1.8e-16 |
| McNemar or Bowker test | definition | 9 | 2.8e-17 |
| calibration test | definition | 9 | 5.1e-16 |

**Table 2. Accuracy: ols_report: influence against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `leverage` | statsmodels | 55 | 1.9e-16 |
| `standardized` | statsmodels | 55 | 1.8e-15 |
| `studentized` | statsmodels | 55 | 1.9e-15 |
| `cooks` | statsmodels | 55 | 1.4e-15 |
| `dffits` | statsmodels | 55 | 1.2e-15 |
| `press` | definition | 2 | 3.2e-16 |
| `pred_r2` | definition | 2 | 2.2e-16 |

**Table 3. Accuracy: ols_report: collinearity against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `vif` | statsmodels | 6 | 7.3e-16 |

**Table 4. Accuracy: ols_report: tests against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `bp.statistic` | statsmodels het_breuschpagan | 2 | 2.4e-15 |
| `bp.p` | statsmodels het_breuschpagan | 2 | 9.4e-16 |
| `bp.f` | statsmodels het_breuschpagan | 2 | 2.6e-15 |
| `bp.fp` | statsmodels het_breuschpagan | 2 | 4.4e-16 |
| `white.statistic` | statsmodels het_white | 2 | 1.7e-15 |
| `white.p` | statsmodels het_white | 2 | 6.1e-16 |
| `white.f` | statsmodels het_white | 2 | 2.2e-15 |
| `white.fp` | statsmodels het_white | 2 | 9.2e-16 |
| `lb.statistic` | statsmodels acorr_ljungbox | 2 | 1.7e-15 |
| `lb.p` | statsmodels acorr_ljungbox | 2 | 7.8e-16 |
| `bg.statistic` | statsmodels acorr_breusch_godfrey | 1 | 1.7e-15 |
| `bg.p` | statsmodels acorr_breusch_godfrey | 1 | 5.0e-16 |
| `bg.f` | statsmodels acorr_breusch_godfrey | 1 | 5.6e-16 |
| `bg.fp` | statsmodels acorr_breusch_godfrey | 1 | 1.8e-15 |
| `reset.f` | statsmodels linear_reset | 1 | 2.1e-15 |
| `reset.fp` | statsmodels linear_reset | 1 | 2.8e-15 |

**Table 5. Accuracy: ols_report: intervals against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `mean_lower` | statsmodels get_prediction | 30 | 7.0e-13 |
| `mean_upper` | statsmodels get_prediction | 30 | 9.4e-13 |
| `pred_lower` | statsmodels get_prediction | 30 | 2.0e-12 |
| `pred_upper` | statsmodels get_prediction | 30 | 1.6e-12 |

**Table 6. Accuracy: ols_report: coefficients against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `stdcoef` | definition | 2 | 4.4e-16 |

**Table 7. Accuracy: glm_report: residuals and influence against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `pearson` | statsmodels GLM | 100 | 4.3e-13 |
| `deviance_residuals` | statsmodels GLM | 100 | 2.4e-13 |
| `leverage` | statsmodels GLM | 100 | 3.5e-14 |
| `cooks` | statsmodels GLM | 100 | 9.7e-14 |
| `standardized` | statsmodels GLM | 100 | 4.1e-13 |
| `vif` | statsmodels | 6 | 4.4e-16 |

**Table 8. Accuracy: glm_report: fit against statsmodels**

| Quantity | Reference | Values compared | Largest difference |
| --- | --- | ---: | ---: |
| `wald` | statsmodels GLM (z squared) | 6 | 4.8e-07 |
| `pearson_chi2` | statsmodels GLM | 2 | 8.8e-14 |
| `lr` | statsmodels GLM (null deviance less deviance) | 2 | 4.2e-10 |
| `deviance` | statsmodels GLM | 2 | 3.6e-09 |
| `od.t` | statsmodels OLS on the auxiliary regression | 1 | 1.9e-14 |
| `od.p` | statsmodels OLS on the auxiliary regression | 1 | 5.9e-15 |

## How to read the tables

Table 1 lists the quantities of the classification report; the tables after it list those of `ols_report` and `glm_report`. A row whose reference is "definition" is checked against the textbook formula worked out directly on the same data, because the libraries do not offer that quantity.

The permanent reference tests next to the sources accept a value when it lies within a relative tolerance of the reference (1e-8 for the classification report, 1e-7 for the regression reports), with a small absolute floor for values that are zero up to rounding. Nearly every difference in the tables is at rounding level, between 1e-17 and 1e-12; the tolerances only leave room for the few quantities that come from an iteration.

## Where the difference is larger

Wald statistics of a generalised fit differ from the reference by up to 4.8e-07, and the likelihood-ratio and deviance statistics by 4e-10 and 4e-09. A generalised fit is found by iteratively reweighted least squares, and the iteration stops when the coefficients move by less than 1e-8. The coefficients therefore agree to about that size, and a statistic that squares a coefficient and divides by a small variance carries the difference further. The reference test allows 1e-5 for the Wald statistic for this reason. It is a property of the stopping rule, not of the formula.

## Differences by design

- **McNemar with equal off-diagonal counts.** When the two off-diagonal counts of a two-class table are equal, the statistic is 0 and the p-value is 1, the convention of R. SciPy and statsmodels return 0.1 for the same table. A unit test of the classification report covers this case, and it is not one of the compared values above.
- **Binary Brier score.** For two classes `brier` is the usual single-class form, the mean squared difference between the probability of the positive class and the outcome. The multi-class form sums over the classes and is twice that value for two classes.

## Not yet covered

The categorical tests `binomtest`, `fisher_exact`, `symmetry_test`, `cohen_kappa`, `normaltest` and the Wilson interval have a permanent reference test of 100 comparisons against SciPy and statsmodels (`categorical_reference_test.cpp`) but are not yet part of this runner, so they are not in the tables above.
