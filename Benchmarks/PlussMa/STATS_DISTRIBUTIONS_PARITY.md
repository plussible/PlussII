# Stats distributions against R

`pdf`, `logpdf`, `cdf`, `logcdf` and the quantile function (`icdf`) of the `pluss::subsp::stats::distr` families, compared with R's `d`, `p` and `q` functions on the same points. Families that R does not provide (Laplace, extreme value, Pareto, Lomax, Rayleigh, inverse Gaussian) are compared with the closed formula written in R. The two noncentral families are compared with their defining Poisson mixture of central laws evaluated in R (R's own noncentral routines are only accurate to about 1e-9 absolute, which hides tail errors). The report says which oracle each row used.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 71 parameter sets, 1598 points per function |

## How the points and errors are chosen

For each parameter set the points are R's own quantiles at probabilities from 1e-12 to 1 - 1e-6 (and each point nudged by 1e-7 relative), plus points outside the support for the bounded families; the discrete families use the integers around those quantiles. The quantile is checked at twelve probabilities from 1e-12 to 1 - 1e-6. The error of a point is the relative error `|pluss - R| / |R|` for `pdf`, `cdf` and `icdf`, and `|pluss - R| / max(1, |R|)` for the two log functions (the quantile is measured against at least 1e-8, since a quantile that is exactly zero can only be located to rounding); a value that is infinite or missing on one side only counts as an infinite error, and one that is the same on both sides counts as zero.

## Results

**Table 1. Accuracy: largest error per family and function over all parameter sets and points.**

| family | oracle | parameter sets | points | pdf | logpdf | cdf | logcdf | icdf |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| Normal | R | 3 | 71 | 1.46e-15 | 4.09e-16 | 6.46e-15 | 5.79e-16 | 6.96e-09 |
| Lognormal | R | 3 | 72 | 1.47e-14 | 1.38e-15 | 1.94e-14 | 7.71e-16 | 2.24e-11 |
| Uniform | R | 1 | 8 | 0 | 0 | 0 | 2.14e-16 | 5.55e-09 |
| Exponential | R | 3 | 72 | 1.69e-15 | 3.42e-16 | 2.24e-16 | 1.93e-16 | 4.02e-12 |
| Gamma | R | 5 | 120 | 2.07e-13 | 4.63e-14 | 1.78e-13 | 1.28e-13 | 4.77e-12 |
| ChiSquare | R | 5 | 120 | 1.10e-13 | 1.89e-14 | 1.02e-13 | 7.42e-14 | 4.47e-12 |
| ChiSquareNoncentral | formula | 3 | 72 | 9.07e-15 | 1.58e-15 | 1.47e-14 | 9.61e-15 | 1.19e-11 |
| Beta | R | 4 | 96 | 8.88e-14 | 6.66e-14 | 8.10e-14 | 6.44e-14 | 7.00e-13 |
| StudentT | R | 5 | 115 | 3.81e-13 | 3.79e-13 | 1.55e-12 | 6.73e-13 | 8.72e-09 |
| F | R | 3 | 72 | 6.73e-15 | 6.11e-15 | 7.47e-15 | 4.00e-15 | 9.86e-11 |
| FNoncentral | formula | 2 | 48 | 5.25e-15 | 1.46e-15 | 5.29e-15 | 1.11e-15 | 1.16e-11 |
| Cauchy | R | 2 | 47 | 1.83e-16 | 3.21e-16 | 2.24e-16 | 1.93e-16 | 1.72e-08 |
| Logistic | R | 2 | 47 | 6.60e-11 | 7.24e-14 | 4.16e-16 | 1.93e-16 | 3.33e-08 |
| Weibull | R | 3 | 72 | 4.57e-15 | 3.16e-16 | 2.24e-16 | 2.57e-16 | 5.74e-12 |
| Binomial | R | 3 | 83 | 1.32e-12 | 4.89e-13 | 2.05e-14 | 1.72e-14 | 0 |
| Poisson | R | 4 | 101 | 1.14e-12 | 2.50e-13 | 1.06e-12 | 8.08e-13 | 0 |
| Geometric | R | 3 | 46 | 3.63e-15 | 5.90e-16 | 4.38e-16 | 2.67e-16 | 0 |
| NegativeBinomial | R | 2 | 37 | 1.10e-14 | 1.69e-15 | 1.99e-15 | 2.22e-15 | 0 |
| Hypergeometric | R | 2 | 39 | 1.49e-13 | 6.15e-14 | 9.51e-14 | 6.18e-14 | 0 |
| Laplace | formula | 2 | 47 | 4.34e-16 | 2.27e-16 | 2.24e-16 | 1.93e-16 | 2.82e-09 |
| ExtremeValue | formula | 2 | 48 | 2.93e-16 | 1.93e-16 | 2.24e-16 | 2.57e-16 | 4.07e-12 |
| Pareto | formula | 2 | 48 | 2.64e-16 | 3.36e-16 | 2.24e-16 | 2.57e-16 | 6.94e-11 |
| Lomax | formula | 2 | 48 | 4.16e-16 | 3.67e-16 | 2.24e-16 | 1.93e-16 | 7.93e-11 |
| Rayleigh | formula | 2 | 48 | 3.43e-16 | 2.51e-16 | 2.24e-16 | 1.93e-16 | 2.01e-12 |
| InverseGaussian | formula | 3 | 21 | 2.90e-14 | 5.86e-16 | 2.46e-14 | 4.41e-16 | n/a |

**Table 2. Accuracy: parameter sets and functions whose largest error exceeds 1e-10 (worst first).**

| family and parameters | function | largest error | at | pluss | R |
|---|---|---:|---:|---:|---:|
| Logistic 0,1 | icdf | 3.33e-08 | 0.5 | -3.33066907388e-16 | 0 |
| Cauchy 0,1 | icdf | 1.72e-08 | 0.5 | -1.7225464242e-16 | 0 |
| StudentT 1 | icdf | 8.72e-09 | 0.5 | -8.71967124502e-17 | 0 |
| StudentT 2.5 | icdf | 7.67e-09 | 0.5 | -7.67133951512e-17 | 0 |
| StudentT 5 | icdf | 7.31e-09 | 0.5 | -7.31166661699e-17 | 0 |
| StudentT 30 | icdf | 7.02e-09 | 0.5 | -7.01549992022e-17 | 0 |
| StudentT 1000 | icdf | 6.96e-09 | 0.5 | -6.95903060159e-17 | 0 |
| Normal 0,1 | icdf | 6.96e-09 | 0.5 | -6.95729106168e-17 | 0 |
| Uniform -1,3 | icdf | 5.55e-09 | 0.25 | -5.55111512313e-17 | 0 |
| Laplace 0,1 | icdf | 2.82e-09 | 0.5 | -2.81892564846e-17 | 0 |

Every row of Table 2 is a quantile whose exact value is zero (the median of a symmetric law, or the lower quartile of the uniform on -1 to 3): the library returns a value within 1e-16 of zero, which is the resolution of the distribution function there, and the quantile is measured against at least 1e-8. No other function of any family is above the threshold.

The program that evaluates the library and the R script that compares it with R, which also writes this report, are [stats_distr_parity.cpp](../../PlussMa/benchmarks/stats_distr_parity.cpp) and [stats_distr_parity.R](../../PlussMa/benchmarks/stats_distr_parity.R).

