# Formula functions

Use this page when you build a column with **Data**, **Assign**, **Expression** and want to know which functions the formula can call, what each takes and what it returns. The sidebar lists the same functions, grouped as below; choose one to insert it.

## How it works

A formula is evaluated on whole columns. A function that takes `value` or `numbers` returns one result for each row, or one number for the whole column, as its group says. A column is written in square brackets, `[Sales]`. A function written with a pair such as `x, y` takes two columns of the same table, as in `CORR([Cost], [Sales])`. A scalar can stand wherever a column can, so `POW([Sales], 2)` squares every row and `[Sales] / SUM([Sales])` divides each row by the column total.

A missing value (a null) stays missing through every function in the groups Math, Text, Dates and Time series. NaN and infinity are values, not nulls, so they pass through the arithmetic the way numbers do; the Missing values group tests for them and replaces them.

**Check** reports an unknown function, a wrong number of arguments or a column that does not exist, and names it. Nothing is created until you choose **Create**.

## The functions

Each group below ends with a complete program that calls its functions on a small table and prints what comes back. A program builds its table in code and evaluates the formulas with `pluss::bi::editor::evaluate_formula`; the editor evaluates the same formulas on the table of the active page.

### Math

Each function takes a column or a number and returns a column of the same length.

| Function | Result |
|---|---|
| `ABS(value)`, `SIGN(value)` | Absolute value; −1, 0 or 1 |
| `SQRT(value)`, `CBRT(value)`, `SQUARE(value)` | Square root; cube root, which keeps the sign of a negative number; square |
| `POW(base, exponent)` | `base` raised to `exponent`, row by row |
| `RECIP(value)` | The reciprocal, 1 / value |
| `MOD(value, divisor)` | The remainder after dividing by `divisor` |
| `HYPOT(x, y)` | The square root of x² + y² |
| `EXP(value)`, `EXP2(value)`, `EXPM1(value)` | e to the value; 2 to the value; e to the value minus 1, exact for small values |
| `LOG(value)`, `LN(value)`, `LOG10(value)`, `LOG2(value)`, `LOG1P(value)` | Natural logarithm (`LOG` and `LN` agree); base 10; base 2; the logarithm of 1 plus the value, exact for small values |
| `ROUND(value)`, `FLOOR(value)`, `CEIL(value)`, `TRUNC(value)`, `FRAC(value)` | Nearest whole number; down; up; towards zero; the part after the point |
| `CLIP(value, lower, upper)` | The value held between the two limits |
| `SIN`, `COS`, `TAN`, `ASIN`, `ACOS`, `ATAN` | Trigonometric functions and their inverses, in radians |
| `SINH`, `COSH`, `TANH`, `ASINH`, `ACOSH`, `ATANH` | Hyperbolic functions and their inverses |
| `DEGREES(value)`, `RADIANS(value)` | Convert between radians and degrees |
| `ERF(value)`, `ERFC(value)` | The error function and its complement |
| `LGAMMA(value)` | The natural logarithm of the gamma function |
| `SIGMOID(value)`, `LOGIT(value)` | 1 / (1 + e^−value); its inverse, ln(p / (1 − p)) for a value between 0 and 1 |

A result that has no value, such as `SQRT` of a negative number or `LOGIT(2)`, is NaN, not a missing value, so a later `ISNAN` finds it.

#### Example

Fifteen math formulas on four columns. The first line of each result is the formula, the rows follow.

<!-- example: bi/formulas/math.cpp -->
```cpp
// Math functions on columns: each formula returns one value for every row.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0}))},
      {"Cost", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"Share", Shelf(pluss::make_series({0.1, 0.25, 0.5, 0.9}))},
      {"Signed", Shelf(pluss::make_series({-27.0, -8.0, 8.0, 27.0}))},
  });

  show(out, data, "POW([Sales], 2)");
  show(out, data, "POW([Sales], 0.5)");
  show(out, data, "RECIP([Cost])");
  show(out, data, "SQRT([Sales])");
  show(out, data, "CBRT([Signed])");
  show(out, data, "HYPOT([Sales], [Cost])");
  show(out, data, "MOD([Sales], 7)");
  show(out, data, "EXP2([Cost])");
  show(out, data, "LOGIT([Share])");
  show(out, data, "SIGMOID([Cost])");
  show(out, data, "FRAC([Share] * 7)");
  show(out, data, "ROUND([Share] * 10)");
  show(out, data, "CLIP([Sales], 5, 20)");
  show(out, data, "LGAMMA([Cost])");
  show(out, data, "ERF([Share])");
  return 0;
}
```

Output

```text
>> POW([Sales], 2)
0  16
1  81
2  256
3  625
ptype: Series

>> POW([Sales], 0.5)
0  2
1  3
2  4
3  5
ptype: Series

>> RECIP([Cost])
0  1
1  0.5
2  0.3333333333
3  0.25
ptype: Series

>> SQRT([Sales])
0  2
1  3
2  4
3  5
ptype: Series

>> CBRT([Signed])
0  -3
1  -2
2  2
3  3
ptype: Series

>> HYPOT([Sales], [Cost])
0  4.123105626
1  9.219544457
2  16.2788206
3  25.3179778
ptype: Series

>> MOD([Sales], 7)
0  4
1  2
2  2
3  4
ptype: Series

>> EXP2([Cost])
0  2
1  4
2  8
3  16
ptype: Series

>> LOGIT([Share])
0  -2.197224577
1  -1.098612289
2  0
3  2.197224577
ptype: Series

>> SIGMOID([Cost])
0  0.7310585786
1  0.880797078
2  0.9525741268
3  0.98201379
ptype: Series

>> FRAC([Share] * 7)
0  0.7
1  0.75
2  0.5
3  0.3
ptype: Series

>> ROUND([Share] * 10)
0  1
1  2
2  5
3  9
ptype: Series

>> CLIP([Sales], 5, 20)
0  5
1  9
2  16
3  20
ptype: Series

>> LGAMMA([Cost])
0  0
1  0
2  0.6931471806
3  1.791759469
ptype: Series

>> ERF([Share])
0  0.112462916
1  0.2763263902
2  0.5204998778
3  0.7969082124
ptype: Series
```
<!-- /example -->

`POW([Sales], 0.5)` and `SQRT([Sales])` give the same column, `CBRT` keeps the sign of the negative values, `LOGIT` of `0.5` is 0, and `FRAC` of `[Share] * 7` leaves the part after the point.

### Statistics

A function in this group returns one number for the column, except `ZSCORE`, which returns one value for each row. Used alone it fills every row of the new column with that number; used with other columns it works as a scalar.

| Function | Result |
|---|---|
| `SUM`, `PRODUCT`, `SUMSQ` | Sum; product; sum of squares |
| `AVG`, `AVERAGE`, `MEAN`, `GEOMEAN`, `HARMEAN`, `RMS` | Arithmetic mean (three names for one function); geometric; harmonic; root mean square |
| `MEDIAN`, `MODE`, `PERCENTILE(numbers, percent)` | Middle value; most common value; the value below which `percent` per cent lie |
| `MIN`, `MAX`, `RANGE`, `IQR` | Smallest; largest; largest minus smallest; the distance between the 25th and 75th percentile |
| `VAR`, `VARP`, `STDEV`, `STDEVP` | Variance and standard deviation of a sample (`VAR`, `STDEV`) and of a whole population (`VARP`, `STDEVP`) |
| `MAD(numbers)` | The median of the distances from the median, a spread that one extreme value cannot move |
| `SE`, `CV` | Standard error of the mean; standard deviation divided by the mean |
| `SKEW`, `KURT` | Skewness and kurtosis |
| `COUNT(column)`, `NDISTINCT(column)` | Number of values that are not missing; number of different values |
| `CORR(x, y)`, `COVAR(x, y)` | Pearson correlation; covariance |
| `SPEARMAN(x, y)`, `KENDALL(x, y)` | Rank correlations, which a few extreme rows move less than `CORR` |
| `ZSCORE(numbers)` | One value for each row: how many standard deviations it lies from the mean |

#### Example

Statistics on a column with one extreme value, 100.

<!-- example: bi/formulas/statistics.cpp -->
```cpp
// Statistics: each returns one number for the whole column, except ZSCORE, which gives one value per row.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0, 100.0}))},
      {"Cost", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
  });

  show(out, data, "SUM([Sales])");
  show(out, data, "MEAN([Sales])");
  show(out, data, "MEDIAN([Sales])");
  show(out, data, "STDEV([Sales])");
  show(out, data, "MAD([Sales])");
  show(out, data, "PERCENTILE([Sales], 90)");
  show(out, data, "IQR([Sales])");
  show(out, data, "CORR([Cost], [Sales])");
  show(out, data, "SPEARMAN([Cost], [Sales])");
  show(out, data, "COUNT([Sales])");
  show(out, data, "NDISTINCT([Cost])");
  show(out, data, "ZSCORE([Cost])");
  show(out, data, "[Sales] / SUM([Sales])");
  return 0;
}
```

Output

```text
>> SUM([Sales])
154
>> MEAN([Sales])
30.8
>> MEDIAN([Sales])
16
>> STDEV([Sales])
39.48037487157385
>> MAD([Sales])
9
>> PERCENTILE([Sales], 90)
70
>> IQR([Sales])
16
>> CORR([Cost], [Sales])
0.8330135611105991
>> SPEARMAN([Cost], [Sales])
1
>> COUNT([Sales])
5
>> NDISTINCT([Cost])
5
>> ZSCORE([Cost])
0  -1.264911064
1  -0.632455532
2  0
3  0.632455532
4  1.264911064
ptype: Series

>> [Sales] / SUM([Sales])
0  0.02597402597
1  0.05844155844
2  0.1038961039
3  0.1623376623
4  0.6493506494
ptype: Series
```
<!-- /example -->

`MEDIAN` is 16 and `MAD` is 9 while `STDEV` is about 39, because the extreme value moves the standard deviation and hardly moves the median and the median absolute deviation. `ZSCORE` is the only function here that returns a value for each row.

### Time series

These functions read the rows in the order of the table, so sort first.

| Function | Result |
|---|---|
| `CUMSUM`, `CUMMIN`, `CUMMAX`, `CUMPROD` | Running sum, minimum, maximum and product |
| `LAG(numbers, periods)`, `LEAD(numbers, periods)` | The value `periods` rows earlier; later. The rows with no partner are missing |
| `DIFF(numbers, periods)` | The value minus the value `periods` rows earlier |
| `MOVAVG(numbers, periods)` | The mean of the last `periods` rows; the first rows average the rows there are |
| `RETURNS(numbers, periods)`, `LOGRETURNS(numbers, periods)` | The relative change over `periods` rows; its natural logarithm |
| `RANK(numbers)`, `DENSERANK(numbers)` | Position from the smallest, tied values sharing the average of their positions; position from the smallest with no gaps after a tie |

#### Example

Time-series functions on a price that repeats 110 in its second and last rows.

<!-- example: bi/formulas/time_series.cpp -->
```cpp
// Time-series functions read the rows in the order of the table.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 108.9, 110.0}))},
  });

  show(out, data, "CUMSUM([Price])");
  show(out, data, "LAG([Price], 1)");
  show(out, data, "LEAD([Price], 1)");
  show(out, data, "DIFF([Price], 1)");
  show(out, data, "MOVAVG([Price], 2)");
  show(out, data, "RETURNS([Price], 1)");
  show(out, data, "LOGRETURNS([Price], 1)");
  show(out, data, "RANK([Price])");
  show(out, data, "DENSERANK([Price])");
  return 0;
}
```

Output

```text
>> CUMSUM([Price])
0  100
1  210
2  309
3  417.9
4  527.9
ptype: Series

>> LAG([Price], 1)
0  NULL
1  100
2  110
3  99
4  108.9
ptype: Series

>> LEAD([Price], 1)
0  110
1  99
2  108.9
3  110
4  NULL
ptype: Series

>> DIFF([Price], 1)
0  NULL
1  10
2  -11
3  9.9
4  1.1
ptype: Series

>> MOVAVG([Price], 2)
0  100
1  105
2  104.5
3  103.95
4  109.45
ptype: Series

>> RETURNS([Price], 1)
0  NULL
1  0.1
2  -0.1
3  0.1
4  0.0101010101
ptype: Series

>> LOGRETURNS([Price], 1)
0  NULL
1  0.0953101798
2  -0.1053605157
3  0.0953101798
4  0.01005033585
ptype: Series

>> RANK([Price])
0  2
1  4.5
2  1
3  3
4  4.5
ptype: Series

>> DENSERANK([Price])
0  2
1  4
2  1
3  3
4  4
ptype: Series
```
<!-- /example -->

`LAG` and `DIFF` leave the first row missing, `MOVAVG` over 2 rows averages what is available in the first row, and `RANK` gives the two equal prices the average of positions 4 and 5 while `DENSERANK` gives them the position 4.

### Missing values

| Function | Result |
|---|---|
| `ISNULL(column)`, `NOTNULL(column)` | True where a value is missing; where it is present |
| `ISNAN(column)`, `ISINF(column)`, `ISFINITE(column)` | True for NaN; for infinity; for an ordinary number |
| `COALESCE(column, fallback)` | The value, or `fallback` where it is missing |
| `FFILL(column)`, `BFILL(column)` | Fill a gap with the previous value; with the next one |
| `INTERPOLATE(numbers)` | Fill a gap on the straight line between its neighbours |

#### Example

A column with two gaps (NULL), and a column with a NaN and an infinity.

<!-- example: bi/formulas/missing.cpp -->
```cpp
// Missing values: a gap (NULL) is a mask, NaN and infinity are values; each group of functions treats them apart.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>
#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  const DataFrame data({
      {"Gaps", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series(std::vector<bool>{true, false, false, true}))},
      {"Mixed", Shelf(pluss::make_series({1.0, nan, std::numeric_limits<double>::infinity(), 4.0}))},
  });

  show(out, data, "ISNULL([Gaps])");
  show(out, data, "COALESCE([Gaps], 0)");
  show(out, data, "FFILL([Gaps])");
  show(out, data, "BFILL([Gaps])");
  show(out, data, "INTERPOLATE([Gaps])");
  show(out, data, "ISNAN([Mixed])");
  show(out, data, "ISINF([Mixed])");
  show(out, data, "ISFINITE([Mixed])");
  return 0;
}
```

Output

```text
>> ISNULL([Gaps])
0  false
1  true
2  true
3  false
ptype: Series

>> COALESCE([Gaps], 0)
0  1
1  0
2  0
3  4
ptype: Series

>> FFILL([Gaps])
0  1
1  1
2  1
3  4
ptype: Series

>> BFILL([Gaps])
0  1
1  4
2  4
3  4
ptype: Series

>> INTERPOLATE([Gaps])
0  1
1  2
2  3
3  4
ptype: Series

>> ISNAN([Mixed])
0  false
1  true
2  false
3  false
ptype: Series

>> ISINF([Mixed])
0  false
1  false
2  true
3  false
ptype: Series

>> ISFINITE([Mixed])
0  true
1  false
2  false
3  true
ptype: Series
```
<!-- /example -->

The gap functions fill the two gaps in four ways; `ISNAN`, `ISINF` and `ISFINITE` tell NaN and infinity apart, and neither counts as a gap.

### Text and dates

| Function | Result |
|---|---|
| `TRIM`, `LTRIM`, `RTRIM` | Remove spaces from both ends; the left; the right |
| `UPPER`, `LOWER`, `PROPER` | Capitals; small letters; a capital at the start of each word |
| `LEN(text)`, `CONCAT(first, second)` | Number of characters; the two texts joined |
| `YEAR`, `QUARTER`, `MONTH`, `DAY`, `WEEKDAY` | The part of a date; `WEEKDAY` counts Sunday as 1 through Saturday as 7 |

#### Example

Text functions on three names, and date functions on three dates.

<!-- example: bi/formulas/text_dates.cpp -->
```cpp
// Text and date functions.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Name", Shelf(pluss::make_note(std::vector<std::string>{"  ada lovelace ", "GRACE HOPPER", "alan"}))},
      {"When", Shelf(pluss::make_timeline({"2023-01-05", "2023-04-20", "2024-07-09"}))},
  });

  show(out, data, "TRIM([Name])");
  show(out, data, "UPPER([Name])");
  show(out, data, "PROPER(TRIM([Name]))");
  show(out, data, "LEN([Name])");
  show(out, data, "CONCAT(TRIM([Name]), '!')");
  show(out, data, "YEAR([When])");
  show(out, data, "QUARTER([When])");
  show(out, data, "MONTH([When])");
  show(out, data, "DAY([When])");
  show(out, data, "WEEKDAY([When])");
  return 0;
}
```

Output

```text
>> TRIM([Name])
0  ada lovelace
1  GRACE HOPPER
2  alan
ptype: Note

>> UPPER([Name])
0    ADA LOVELACE 
1  GRACE HOPPER
2  ALAN
ptype: Note

>> PROPER(TRIM([Name]))
0  Ada Lovelace
1  Grace Hopper
2  Alan
ptype: Note

>> LEN([Name])
0  15
1  12
2  4
ptype: Series

>> CONCAT(TRIM([Name]), '!')
0  ada lovelace!
1  GRACE HOPPER!
2  alan!
ptype: Note

>> YEAR([When])
0  2023
1  2023
2  2024
Name: When, ptype: Series

>> QUARTER([When])
0  1
1  2
2  3
Name: When, ptype: Series

>> MONTH([When])
0  1
1  4
2  7
Name: When, ptype: Series

>> DAY([When])
0  5
1  20
2  9
Name: When, ptype: Series

>> WEEKDAY([When])
0  5
1  5
2  3
ptype: Series
```
<!-- /example -->

`UPPER` keeps the spaces that `TRIM` removes, `LEN` counts them, and `WEEKDAY` counts Sunday as 1, so 5 January 2023, a Thursday, is 5.

### Ranges and logic

| Function | Result |
|---|---|
| `IF(condition, yes, [no])` | `yes` where the condition holds, otherwise `no` (missing if left out) |
| `SWITCH(value, case, result, ..., [default])` | The result of the first case that equals the value |
| `LET(name, value, ..., [result])` | Names one or more values; the last argument, when it stands alone, is the result that may use the names |
| `FOR(collection, body, empty)` | Evaluates `body` with `ITEM` standing for the collection; gives `empty` when the collection has no rows |
| `ROWS(range)`, `COLUMNS(range)`, `COLUMN(table, name)` | Number of rows; of columns; a column of a table by its name |
| `PICK(column, row, ...)` | The values of a column at the given rows |
| `FILTER(range, condition)` | The rows of a range where the condition holds |

#### Example

The logic and range functions on a numeric column and a text column.

<!-- example: bi/formulas/logic.cpp -->
```cpp
// Logic and range functions.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0}))},
      {"Region", Shelf(pluss::make_note(std::vector<std::string>{"East", "West", "East", "North"}))},
  });

  show(out, data, "IF([Sales] > 10, 'big', 'small')");
  show(out, data, "SWITCH([Region], 'East', 1, 'West', 2, 0)");
  show(out, data, "LET(k, 3, [Sales] * k)");
  show(out, data, "FOR([Sales], SUM(ITEM), 0)");
  show(out, data, "PICK([Sales], 1, 4)");
  show(out, data, "FILTER([Sales], [Region] == 'East')");
  show(out, data, "ROWS([Sales])");
  return 0;
}
```

Output

```text
>> IF([Sales] > 10, 'big', 'small')
0  small
1  small
2  big
3  big
ptype: Note

>> SWITCH([Region], 'East', 1, 'West', 2, 0)
0  1
1  2
2  1
3  0
ptype: Series

>> LET(k, 3, [Sales] * k)
0  12
1  27
2  48
3  75
ptype: Series

>> FOR([Sales], SUM(ITEM), 0)
54
>> PICK([Sales], 1, 4)
0  4
3  25
Name: Sales, ptype: Series

>> FILTER([Sales], [Region] == 'East')
0  4
2  16
Name: Sales, ptype: Series

>> ROWS([Sales])
4
```
<!-- /example -->

`FOR` runs its body once with `ITEM` standing for the whole column, so `SUM(ITEM)` is the column total; `PICK` takes rows 1 and 4, counted from 1, and keeps their positions.

## Decisions

- To measure how far each row is from the rest, use `ZSCORE`, or compare with `MAD` when a few extreme rows would distort the standard deviation.
- To undo a growth rate, use `LOGRETURNS` and add them, or `RETURNS` and multiply `1 + value`.
- To turn a column of probabilities into scores that a straight line can follow, use `LOGIT`; `SIGMOID` turns the scores back.

## Pitfalls

Each of these is a mistake the program below makes on purpose; the output shows what the editor answers.

- **A column without brackets.** `SQRT(Sales)` is refused with a message that names `Sales`; write `[Sales]`.
- **A power of a negative number.** `POW([Signed], 0.5)` is NaN for the negative rows; `CBRT` is the cube root that takes them.
- **A percent between 0 and 1.** `PERCENTILE([Sales], 0.9)` is the 0.9th percentile, close to the smallest value; the 90th percentile is `PERCENTILE([Sales], 90)`. A percent above 100 is refused.
- **The larger of two columns.** There is no two-column `MAX`; write `IF([A] > [B], [A], [B])`.

<!-- example: bi/formulas/pitfalls.cpp -->
```cpp
// Mistakes that are easy to make, and what each shows.
#include <BI_tools/Formula.h>
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <variant>

using pluss::table::DataFrame;
using pluss::table::Shelf;

// Evaluates one formula on the table and prints what it returns: a column, one number, a text, or the error message.
static void show(pluss::tils::OutputEngine& out, const DataFrame& data, const std::string& formula) {
  out.writeln(">> " + formula);
  try {
    const auto result = pluss::bi::editor::evaluate_formula(formula, data);
    if (const auto* column = std::get_if<Shelf>(&result)) out.writeln(*column);
    else if (const auto* number = std::get_if<double>(&result)) out.writeln(*number);
    else if (const auto* text = std::get_if<std::string>(&result)) out.writeln(*text);
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
}

int main() {
  pluss::tils::OutputEngine out;
  const DataFrame data({
      {"Sales", Shelf(pluss::make_series({4.0, 9.0, 16.0, 25.0}))},
      {"Signed", Shelf(pluss::make_series({-27.0, -8.0, 8.0, 27.0}))},
      {"A", Shelf(pluss::make_series({3.0, 1.0, 5.0, 2.0}))},
      {"B", Shelf(pluss::make_series({2.0, 4.0, 1.0, 6.0}))},
  });

  show(out, data, "SQRT(Sales)");
  show(out, data, "POW([Signed], 0.5)");
  show(out, data, "CBRT([Signed])");
  show(out, data, "PERCENTILE([Sales], 0.9)");
  show(out, data, "PERCENTILE([Sales], 90)");
  show(out, data, "PERCENTILE([Sales], 150)");
  show(out, data, "IF([A] > [B], [A], [B])");
  show(out, data, "MAX([A], [B])");
  return 0;
}
```

Output

```text
>> SQRT(Sales)
Formula at character 6: unknown name 'Sales'; use data[column] for a column
>> POW([Signed], 0.5)
0  NaN
1  NaN
2  2.828427125
3  5.196152423
ptype: Series

>> CBRT([Signed])
0  -3
1  -2
2  2
3  3
ptype: Series

>> PERCENTILE([Sales], 0.9)
4.135
>> PERCENTILE([Sales], 90)
22.3
>> PERCENTILE([Sales], 150)
Formula at character 1: the percentile must lie between 0 and 100
>> IF([A] > [B], [A], [B])
0  3
1  4
2  5
3  6
ptype: Series

>> MAX([A], [B])
Formula at character 1: MAX expects 1 argument(s)
```
<!-- /example -->

## Where next

- [Work with data](editor-data.md) shows **Assign** and the other column steps.
- [Concepts](editor-concepts.md) explains missing values, NaN and infinity.
