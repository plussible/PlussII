# Stats hypothesis tests against R

The tests of `pluss::subsp::stats::inference::hypothesis` compared with R on the same data: the t tests, the variance tests, the rank tests, the Kolmogorov-Smirnov tests, the analysis of variance, the chi-square tests, the binomial and Fisher exact tests, the symmetry tests and Cohen's kappa. R's own test functions are the oracle where R has them (`t.test`, `var.test`, `wilcox.test`, `ks.test`, `oneway.test`, `chisq.test`, `binom.test`, `fisher.test`, `mcnemar.test`) and a simulation of the null distribution for the Jarque-Bera p-value (R has no finite-sample version; MATLAB's `jbtest` is listed beside it); the z test, the variance test of one sample, the D'Agostino-Pearson test, the asymptotic Kolmogorov-Smirnov p-value with the Stephens correction (R's asymptotic p-value omits the correction), the Wilson interval, Bowker's test and kappa have no R base function and are compared with the defining formula written in R. The report says which oracle each row used.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 147 test cases, 493 compared values |

## How the cases are chosen

The data are seeded draws: normal samples of 10, 12, 15, 40 and 200 values, skewed exponential samples, integer samples with ties, and three- and four-group samples. Every test runs with each tail (both, left, right) where it has one, and every rank or Kolmogorov-Smirnov test runs with the exact and with the asymptotic p-value where both exist. Exact rank tests use samples without ties, since R has no exact distribution with ties. The error of a value is the relative error `|pluss - R| / |R|`; a value equal on both sides counts as zero. The confidence intervals are compared for the two-sided tests.

## Results

**Table 1. Accuracy: largest relative error per test, split between the p-value and every other reported value.**

| test | oracle | cases | values | p-value | other values |
|---|---|---:|---:|---:|---:|
| ttest | R | 9 | 42 | 3.88e-15 | 8.77e-15 |
| ttest_paired | R | 3 | 14 | 3.76e-15 | 2.60e-15 |
| ttest2 | R | 12 | 56 | 4.20e-15 | 7.06e-15 |
| ztest | formula | 3 | 11 | 8.12e-16 | 1.46e-16 |
| vartest | formula | 3 | 11 | 7.77e-16 | 5.92e-16 |
| vartest2 | R | 3 | 14 | 5.07e-15 | 1.16e-15 |
| f_ratio | R | 3 | 14 | 5.07e-15 | 1.16e-15 |
| ranksum | R | 9 | 18 | 1.71e-15 | 0 |
| signrank | R | 6 | 12 | 5.22e-14 | 0 |
| signrank_paired | R | 6 | 12 | 6.51e-16 | 0 |
| signtest | R | 6 | 18 | 1.58e-15 | 0 |
| kstest | R | 18 | 36 | 1.05e-14 | 5.92e-16 |
| kstest2 | R | 6 | 12 | 6.95e-15 | 0 |
| jbtest | formula | 11 | 33 | n/a | 3.89e-15 |
| normaltest | formula | 11 | 66 | 9.66e-14 | 4.91e-13 |
| anova_1w | R | 2 | 12 | 8.36e-15 | 2.70e-15 |
| chisq_gof | R | 3 | 9 | 2.80e-16 | 1.19e-16 |
| chisq_indep | R | 2 | 6 | 4.02e-16 | 1.93e-16 |
| binomtest | R | 12 | 48 | 1.33e-14 | 1.51e-15 |
| fisher_exact | R | 12 | 24 | 2.87e-14 | 0 |
| symmetry_test | R | 3 | 9 | 8.96e-15 | 2.10e-16 |
| cohen_kappa | formula | 4 | 16 | 1.26e-14 | 5.44e-16 |

No value has an error above 1e-08.

**Table 3. Accuracy: Jarque-Bera p-value against the simulated null distribution (hundreds of thousands to two million simulated samples of each size).**

| sample | n | statistic | pluss | simulated | MATLAB | verdict |
|---|---:|---:|---:|---:|---:|---|
| normal n10 | 10 | 0.959678 | 0.286404 | 0.2864 (+/- 0.00032) | 0.2862 | within 4 standard errors |
| normal n25 | 25 | 0.299896 | 0.846513 | 0.847 (+/- 0.00023) | 0.5 | within 4 standard errors |
| n30 | 30 | 4.85135 | 0.0431348 | 0.04329 (+/- 0.00012) | 0.04322 | within 4 standard errors |
| normal n50 | 50 | 0.382319 | 0.80708 | 0.8074 (+/- 0.00028) | 0.5 | within 4 standard errors |
| normal n100 | 100 | 2.38376 | 0.213346 | 0.2137 (+/- 0.00029) | 0.2137 | within 4 standard errors |
| n200 | 200 | 1.02465 | 0.567632 | 0.5676 (+/- 0.00035) | 0.5 | within 4 standard errors |
| exp n60 | 60 | 9.92585 | 0.0158207 | 0.0159 (+/- 8.2e-05) | 0.01594 | within 4 standard errors |
| exp200 | 200 | 547.526 | 1.93941e-115 | < 5e-07 | 0.001 | within 4 standard errors |
| t5 n500 | 500 | 145.404 | 7.52984e-30 | < 8.3e-07 | 0.001 | within 4 standard errors |
| normal n1000 | 1000 | 2.30564 | 0.301093 | 0.3017 (+/- 0.00059) | 0.3029 | within 4 standard errors |
| t5 n3000 | 3000 | 727.583 | 1.0171e-158 | < 4.8e-06 | 0.001 | within 4 standard errors |

The Jarque-Bera p-value is read from a table of the simulated null for sample sizes below a few thousand, as in MATLAB, since the chi-square limit is a poor guide there. MATLAB's own table stops at 0.001 and 0.5 and reports those values beyond; pluss continues the tail, so the simulated value, not MATLAB, is the oracle.

The program that runs the tests in the library and the R script that compares it with R, which also writes this report, are [stats_tests_parity.cpp](../../PlussMa/benchmarks/stats_tests_parity.cpp) and [stats_tests_parity.R](../../PlussMa/benchmarks/stats_tests_parity.R).

