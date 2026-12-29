# Stats time series against R

The time-series tools of `pluss::subsp::stats::ts` compared with R on the same series: autocorrelation and partial autocorrelation, the Ljung-Box test, the classical decomposition, and the ARIMA and seasonal ARIMA fits by exact maximum likelihood with their forecasts and prediction standard errors. R's `acf`, `pacf`, `Box.test`, `decompose` and `arima` are the oracle where they exist; the unbiased autocorrelations, the ARCH test, the augmented Dickey-Fuller statistic and the KPSS statistic are compared with the defining formula written in R. The report says which oracle each row used.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 76 calls, 177 compared values |

## How the cases are chosen

Seeded series: an autoregressive series of 200 values, a moving-average series of 150, an ARMA series of 250, a random walk of 150, a monthly seasonal series of 132 and a multiplicative one of 96, and an ARCH series of 400. The error of a value is the largest relative error `|pluss - R| / |R|` over its elements. The fitted models are compared to 1e-4, since both programs stop an iterative search at their own tolerance; the log-likelihood at the fitted parameters, which is flat there, is compared to 1e-6. Every other value is compared to 1e-8.

## Results

**Table 1. Accuracy: largest relative error per tool.**

| tool | oracle | calls | values | largest error | allowed |
|---|---|---:|---:|---:|---:|
| acf | R | 12 | 12 | 2.85e-15 | 1.00e-08 |
| pacf | R | 8 | 8 | 5.51e-12 | 1.00e-08 |
| ljung_box | R | 12 | 36 | 3.67e-14 | 1.00e-08 |
| arch_lm | formula | 4 | 12 | 5.10e-15 | 1.00e-08 |
| adf | formula | 18 | 18 | 3.45e-13 | 1.00e-08 |
| kpss | formula | 12 | 24 | 2.32e-14 | 1.00e-08 |
| decompose | R | 2 | 6 | 1.54e-13 | 1.00e-08 |
| arima | R | 6 | 49 | 5.73e-05 | 1.00e-04 |
| sarima | R | 2 | 12 | 2.97e-05 | 1.00e-04 |

No value is above its allowed error.

The program that runs the tools in the library and the R script that compares it with R, which also writes this report, are [stats_ts_parity.cpp](../../PlussMa/benchmarks/stats_ts_parity.cpp) and [stats_ts_parity.R](../../PlussMa/benchmarks/stats_ts_parity.R).

