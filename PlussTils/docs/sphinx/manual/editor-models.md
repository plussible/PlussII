# Fit models

```{raw} html
<meta name="pluss-doc-kind" content="guide">
```

[PlussBI editor](editor.md)

**Applies to:** the PlussBI editor.

A regression explains one numeric column by others: how much a product's price rises with its cost, how a count changes with a size, how far each row sits from the trend. This page fits one on a table and reads the result as a table or as new columns.

## How it works

The **Models** tab holds three commands. **Regression** fits a model and shows its result as the current view, in the same way **Summarize** does, so undo returns to the original rows. **Classification** fits a yes-or-no model and scores it. **Predictions** adds what a model predicts for each row, or the distance from it, as a new column. Each opens a form in the blue sidebar. The fit itself is the statistics library's; the editor only collects the choices.

A row with a missing value in the response or in any predictor is left out of the fit. Its fitted value and residual are missing too, so the new column keeps one entry for every row of the table.

## Fit a model

1. Open the table, then choose **Models**, then **Regression**.
2. Under **Result**, choose **Regression coefficients** or **Regression fit statistics**.
3. Pick the **Response**, a numeric column.
4. Tick the **Predictors**. A numeric column enters as it is. A text column turns into one 0/1 column for each of its values except the first in sorted order, which is the reference the others are measured from, and its terms are named `column=value`.
5. Choose the **Model**, then **Fit model**.

For a product table with a price and a cost, a linear fit of price on cost gives an intercept near 19.2 and a slope near 1.68 with a very large t statistic, so each unit of cost adds about 1.68 to the price.

| Model | Use it for | Response |
|---|---|---|
| Linear | A number that changes steadily with the predictors | Any number |
| Polynomial | A curve; **Polynomial degree** sets how bent | Any number |
| Poisson | Counts | Zero or a positive whole number |
| Logistic | A yes or no | 0 or 1 |
| Quantile | The median, or another quantile, instead of the mean; **Quantile** sets which | Any number |

## Read the result

**Regression coefficients** has one row per term, with its estimate, standard error, the test statistic (t for the linear, polynomial and quantile models, z for Poisson and logistic), p value and the lower and upper ends of the confidence interval. The intercept is the first row, named `const`.

**Regression fit statistics** has one row per statistic. The linear and polynomial models give R squared, adjusted R squared, residual standard error, the F statistic and its p value, log-likelihood, AIC, BIC and Durbin-Watson. Poisson and logistic give the deviance, the null deviance, pseudo R squared, log-likelihood, AIC, BIC, the number of iterations and whether the fit converged. Quantile gives the quantile, pseudo R squared, the objective and the iterations. Every model starts with the number of rows used and the number left out.

## Score a classification model

Choose **Models**, then **Classification**, to explain a column of classes with other columns, and to see how well the model tells the classes apart. The column is either a yes-or-no column of 0 and 1 (a customer returned an item or did not, a home is owned or not) or a column with a few different whole or decimal values, such as the number of children, where each value is a class. A column of text such as Y and N is turned into numbers first, for example with **Text matches pattern** under **Data**, **Operations**. The predictors are chosen as for **Regression**.

The model is a logistic regression. For a yes-or-no column it is the binomial model, and **Threshold** under **Options** sets where a probability turns into a predicted 1; it is 0.5 unless changed. For several classes it is a multinomial model: the lowest value is the reference class, every other class has its own coefficients against it, and a row is predicted as its most probable class, so **Threshold** does not apply. A column with more than 20 different values is refused, because it is a measurement and not a set of classes.

Under **Result**, choose:

- **Scores**: rows used and left out, then accuracy, log loss and Brier score for every model. A yes-or-no model adds precision, recall, specificity, F1, balanced accuracy, ROC AUC and KS. A model of several classes adds the number of classes, balanced accuracy, ROC AUC averaged over the classes, and precision, recall and F1 averaged three ways: **Macro** counts each class once, **Weighted** counts each class by its rows, and **Micro** counts every row once (it always equals the accuracy).
- **Coefficients**: one row for each class other than the reference and each term, with the estimate, its standard error, z, p-value and the interval. The estimate is the change in the log-odds of the class against the reference for one unit of the term. For a yes-or-no column the class is 1 and the table is that of the Logistic model under **Regression**.
- **Confusion matrix**: the rows are the actual classes, the columns the predicted classes, so the diagonal holds the rows the model got right. The classes are named by their values.
- **By class**: one row for each class, with its rows, precision, recall, F1 and ROC AUC of that class against the rest. For a yes-or-no model the two rows are the 0 class and the 1 class.
- **ROC curve**: one row for each distinct probability, with the false positive rate and the true positive rate, ready to draw as a line plot. It is drawn for a yes-or-no column; for several classes it is refused, and **By class** gives the AUC of each.
- **Full scores**: every overall score of the full report, one row each, with the interval of the accuracy and of kappa: error rate, no-information rate, top-k accuracy, Matthews correlation, Cohen kappa and quadratic kappa, log loss, Brier score, the ROC AUC of each kind, average precision and the calibration error. A yes-or-no model adds the thresholds that maximise Youden's J and the F1.
- **Tests**: the hypothesis tests of the report, each with its statistic, degrees of freedom and p-value: accuracy against the no-information rate, kappa against zero, whether the predicted class is independent of the actual class, whether the errors between classes are symmetric (McNemar for two classes, Bowker for more) and whether the confidence matches the accuracy. A small p-value is evidence against the statement; on few rows these tests have little power, so read them with the number of rows.
- **Rates by class**: every rate of each class against the rest, one row for each class: precision, recall, specificity, predictive values, error rates, F1, Jaccard, informedness, markedness, Matthews correlation, likelihood ratios, odds ratio, intervals of recall and precision, ROC AUC, Gini, average precision, KS, Brier score, log loss and the exact test.
- **Calibration**: the bins of the confidence in the predicted class that hold rows, with the mean confidence, the share predicted right and the gap. A well-calibrated model has a gap near 0 in every bin.

Read accuracy together with balanced accuracy and AUC. When one class is far more common, a model that predicts it for every row scores a high accuracy, while its balanced accuracy is only one over the number of classes. A table of customers where two thirds own a home shows exactly that: income and number of children say little about ownership, so at a threshold of 0.5 every customer is predicted an owner, accuracy equals the share of owners, and the balanced accuracy of 0.5 gives it away. The same holds for the number of children explained by income: six classes, and a balanced accuracy only a little above one sixth.

**Predictions** also adds **Add predicted probability** and **Add predicted class** columns for the same model. For a yes-or-no model the probability is that of a 1 and the class uses the threshold; for several classes the class is the most probable one, as its value, and the probability is that of the class it names.

## Options

Under **Options**:

- **Polynomial degree** applies to the Polynomial model.
- **Quantile** is a number between 0 and 1 and applies to the Quantile model; 0.5 is the median.
- **Confidence level** sets the interval, 0.95 by default.
- **Standard errors** applies to the Linear model. **Classical** assumes every row has the same spread of error. **HC0** to **HC3** do not: they keep the same coefficients and change the standard errors, intervals and p values. **HC3** is the cautious choice for a small table, and **HC1** or **HC0** suits a large one. Choosing a robust option for another model is refused.

## Add predictions

**Models**, then **Predictions**, asks for the same response, predictors and model, and a name for the new column. **Add regression fitted values** gives what the model predicts for each row. **Add regression residuals** gives the response minus that prediction, so a large residual marks a row that sits far from the trend.

## Decisions

- Use the coefficients table to read an effect and the fit statistics to judge the model as a whole.
- Use residuals to find rows the model explains badly, then filter on that column.
- Choose a robust standard error when the residuals fan out as a predictor grows.

## Pitfalls

- A Logistic response must be 0 or 1, and a Poisson response must not be negative. The response of **Classification** needs at least two and at most 20 different values. Anything else is refused with a message.
- A model needs more complete rows than terms. A table with many missing values or a text column with many values can leave too few, and the fit is refused.
- A text column with a value for every row turns into many columns. Pick a column with a few values.
- The response cannot also be a predictor.

## Where next

- [Work with data](editor-data.md) cleans a table before it is modelled.
- [Build plots](editor-plots.md) draws the fitted values against the response, or the ROC curve as a line.
