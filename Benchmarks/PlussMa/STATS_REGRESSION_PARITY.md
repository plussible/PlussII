# Stats regression against R

`pluss::subsp::stats::regression::ols_fit`, `ols_report`, `glm_fit` and `glm_report` compared with R's `lm`, `glm` and their influence functions on the same data. The robust covariances (HC0 to HC3), the Breusch-Pagan statistic and the case-weighted fits are compared with the defining formula written in R; everything else is R's own output. The report says which oracle each row used.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 25 fits, 297 compared values |

## How the cases are chosen

Seeded data with mildly correlated predictors: least-squares fits with 25, 80 and 300 rows (the last with a variance that grows with the first predictor), each with the plain covariance and with HC0, HC1, HC2 and HC3, plus a fit without intercept and a case-weighted fit; generalised fits for binomial with logit link (also weighted), Poisson with log link (also with an offset and without intercept), Poisson with identity link, and normal with identity and log links. The error of a value is the largest relative error `|pluss - R| / |R|` over its elements (a reference value of zero is measured against 1e-9 of the largest in the group).

## Results

**Table 1. Accuracy: largest relative error per kind of output.**

| model | output | fits | values | largest error |
|---|---|---:|---:|---:|
| ols | coefficients | 17 | 17 | 1.85e-14 |
| ols | standard errors, t and z values, p-values, intervals | 17 | 66 | 6.02e-13 |
| ols | fitted values, residuals and linear predictor | 3 | 6 | 3.45e-12 |
| ols | fit statistics (R-squared, F, log-likelihood, AIC, BIC, deviance, dispersion, Durbin-Watson) | 5 | 42 | 1.42e-14 |
| ols | diagnostics (leverage, standardised and studentised residuals, Cook's distance, DFFITS, PRESS, intervals, Breusch-Pagan, Pearson and deviance residuals) | 3 | 36 | 4.21e-11 |
| glm | coefficients | 8 | 8 | 9.82e-13 |
| glm | standard errors, t and z values, p-values, intervals | 8 | 24 | 1.12e-11 |
| glm | fitted values, residuals and linear predictor | 8 | 16 | 4.51e-12 |
| glm | fit statistics (R-squared, F, log-likelihood, AIC, BIC, deviance, dispersion, Durbin-Watson) | 8 | 64 | 3.85e-09 |
| glm | diagnostics (leverage, standardised and studentised residuals, Cook's distance, DFFITS, PRESS, intervals, Breusch-Pagan, Pearson and deviance residuals) | 3 | 18 | 5.23e-13 |

No value has an error above 1e-08.

The program that fits the models in the library and the R script that compares it with R, which also writes this report, are [stats_regression_parity.cpp](../../PlussMa/benchmarks/stats_regression_parity.cpp) and [stats_regression_parity.R](../../PlussMa/benchmarks/stats_regression_parity.R).

