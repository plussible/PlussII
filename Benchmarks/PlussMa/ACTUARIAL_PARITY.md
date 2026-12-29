# Actuarial tools against closed-form definitions in R

The actuarial tools of `pluss::subsp::actuarial` (mortality laws, life tables, present values of life benefits, commutation columns, the valuation operator, loss frequency and severity models, layers and limited expected values, ratemaking and credibility, and chain-ladder and Bornhuetter-Ferguson reserving) compared with the textbook definitions written in R, using R's own distribution functions for the loss laws. No actuarial package is installed in R, so each oracle is the formula the tool's documentation states. The data are seeded and the same file feeds both programs.

## Environment

| Item | Value |
|---|---|
| Date | 2026-12-29 |
| R | R version 4.2.2 (2022-10-31) on aarch64-apple-darwin20 |
| Cases | 45 calls, 283 compared values |

## Results

The error of a value is the largest relative error `|pluss - R| / |R|` over its elements, where an element smaller than one millionth of the largest element of its vector is measured against that millionth. The limited expected values integrate a density numerically in the library and are compared to 1e-6; every other value is compared to 1e-9.

**Table 1. Accuracy: largest relative error per group of tools.**

| group | calls | values | largest error | allowed |
|---|---:|---:|---:|---:|
| Mortality laws | 4 | 24 | 2.44e-12 | 1.00e-09 |
| Life tables | 7 | 50 | 1.10e-13 | 1.00e-09 |
| Present values | 8 | 56 | 1.11e-10 | 1.00e-09 |
| Valuation operator | 3 | 18 | 2.22e-15 | 1.00e-09 |
| Frequency and severity | 4 | 32 | 9.74e-15 | 1.00e-09 |
| Layers and limits | 3 | 27 | 2.67e-16 | 1.00e-09 |
| Limited expected values | 3 | 12 | 6.98e-07 | 1.00e-06 |
| Ratemaking and credibility | 2 | 28 | 4.23e-16 | 1.00e-09 |
| Loss triangles | 3 | 36 | 2.46e-16 | 1.00e-09 |

No value is above its allowed error.

The program that runs the tools in the library and the R script that compares it with R, which also writes this report, are [actuarial_parity.cpp](../../PlussMa/benchmarks/actuarial_parity.cpp) and [actuarial_parity.R](../../PlussMa/benchmarks/actuarial_parity.R).

