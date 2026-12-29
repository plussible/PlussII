# Stats maximum-likelihood fits against R

`pluss::subsp::stats::distr::Distribution::MLE` compared with R: `MASS::fitdistr` (with a tight optimiser tolerance) for the normal, lognormal, exponential, Weibull, logistic, Cauchy, Poisson and beta laws, and the closed-form estimates written in R for the Laplace, Rayleigh and geometric laws. Each family is fitted to a sample of 40 and to one of 400 values. The report says which oracle each row used.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 22 fits, 60 compared values |

## Results

The error of a value is the largest relative error `|pluss - R| / |R|` over its elements. The estimates are compared to 1e-5, since both programs stop an iterative search at their own tolerance; the log-likelihood at the estimates, which is flat there, to 1e-9; the standard errors, which both programs take from a numerical second derivative, to 1e-3.

**Table 1. Accuracy: largest relative error per family.**

| family | oracle | fits | estimates | log-likelihood | standard errors |
|---|---|---:|---:|---:|---:|
| Normal | R | 2 | 1.46e-08 | 5.77e-16 | 1.36e-07 |
| Lognormal | R | 2 | 6.85e-09 | 2.03e-15 | 2.65e-07 |
| Exponential | R | 2 | 1.67e-08 | 1.23e-15 | 1.81e-07 |
| Weibull | R | 2 | 1.07e-07 | 9.52e-15 | 3.91e-07 |
| Logistic | R | 2 | 5.60e-07 | 1.13e-13 | 1.32e-06 |
| Cauchy | R | 2 | 1.45e-07 | 2.43e-15 | 5.29e-06 |
| Poisson | R | 2 | 1.00e-08 | 8.91e-15 | 2.81e-07 |
| Beta | R | 2 | 2.33e-07 | 5.52e-14 | 3.36e-07 |
| Laplace | formula | 2 | 1.65e-08 | 7.93e-16 | n/a |
| Rayleigh | formula | 2 | 5.02e-09 | 4.84e-16 | n/a |
| Geometric | formula | 2 | 1.43e-08 | 3.49e-15 | n/a |

No value is above its allowed error.

The program that fits the models in the library and the R script that compares it with R, which also writes this report, are [stats_mle_parity.cpp](../../PlussMa/benchmarks/stats_mle_parity.cpp) and [stats_mle_parity.R](../../PlussMa/benchmarks/stats_mle_parity.R).

