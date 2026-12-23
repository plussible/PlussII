<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c2f6b30b3a4b -->

# DataFrame::notinf

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::notinf(pluss::RangeView<std::string_view> features = {}) const

template <class NameRange>
template <class NameRange> DataFrame DataFrame::notinf(const NameRange& features) const
```

## What It Does

Returns a Bool result of the same shape as the input that is `true` wherever a cell does **not** hold an infinity. The answer is about the **value** in the cell: a missing cell has no value, so it is never a `NaN` and never infinite.

Three different things can sit in a numeric cell, and PlussMic keeps them apart on purpose:

| A cell can be | It means | Ask about it with |
|---|---|---|
| `NULL` | no value was recorded (the validity mask says so) | `isnull`, `notnull`, `dropnull`, `fillnull` |
| `NaN` | a value that is not a number: `0/0`, `x % 0`, `sqrt(-1)` | `isnan`, `notnan`, `dropnan`, `fillnan` |
| `+inf` / `-inf` | a value that is unbounded: `5/0`, `log(0)`, overflow | `isinf`, `notinf`, `isposinf`, `isneginf`, `dropinf`, `dropposinf`, `dropneginf`, `fillinf`, `fillposinf`, `fillneginf` |
| any of the three | not an ordinary number | `invalid`, `dropinvalid`, `fillinvalid` |

`notinf()` answers one precise question. Here is what it says for each kind of cell:

| A cell holding | `notinf()` |
|---|---|
| An ordinary number (`1`, `5`) | `true` |
| `NaN` | `true` |
| `+inf` | `false` |
| `-inf` | `false` |
| `NULL` (missing) | `true` |

`DataFrame` applies the one-dimensional rule of [`Shelf`](../shelf/notinf.md) to its numeric features. Features of the same numeric type are processed together in one batch, so the cost grows with the amount of data, not with the number of features.

- `NULL` is **not** `NaN`. A missing cell has no value, so `isnan`/`isinf`/`isposinf`/`isneginf` are `false` for it and the `not...` forms are `true`. Ask `isnull` for missing cells and `invalid` for "missing or not an ordinary number".
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- Statistics skip `NULL` cells and **do not** skip `NaN`: a `NaN` makes `sum()`, `mean()`, `min()`, `max()`, `median()` and `std()` of its column `NaN`, and `count()` counts it as a value. An infinity propagates the way arithmetic says it should (`sum` of a column holding `+inf` is `+inf`). Use `dropnan()` (or `dropinvalid()`) first when a statistic should ignore them.
- `features` accepts a brace list of names (`{"a", "b"}`), a `std::vector<std::string>` or any other range of names. An unknown name throws a `pluss::Error`.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

**features** (range of names, optional)

    The features to look at. Omitted or empty means every feature. Only these features appear in the result.

## Returns

`DataFrame`
    A frame of Bool features with the same cases and case labels. With `features` given, only those features appear in the result. A feature that cannot hold NaN or infinity (integers, text, times) comes back all `false` (all `true` for the `not...` methods).

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark every row that does **not** hold an infinity, in data that holds all four kinds of cell.

<!-- example: table/reference/dataframe/notinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto out = x.notinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
==================
     | a      b   
------------------
0    | true   true
1    | true   true
2    | false  true
3    | false  true
4    | true   true
5    | true   true
------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 2

Ask the three questions on the same data, side by side.

<!-- example: table/reference/dataframe/notinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto missing = x.isnull();
  auto asked = x.notinf();
  auto either = x.invalid();
  std::cout << "isnull\n";
  std::cout << missing << "\n";
  std::cout << "notinf\n";
  std::cout << asked << "\n";
  std::cout << "invalid\n";
  std::cout << either << "\n";
  return 0;
}
```

Output

```text
isnull
===================
     | a      b    
-------------------
0    | false  false
1    | false  false
2    | false  false
3    | false  false
4    | true   false
5    | false  false
-------------------
[6 cs x 2 feat]
notinf
==================
     | a      b   
------------------
0    | true   true
1    | true   true
2    | false  true
3    | false  true
4    | true   true
5    | true   true
------------------
[6 cs x 2 feat]
invalid
===================
     | a      b    
-------------------
0    | false  false
1    | true   true 
2    | true   true 
3    | true   false
4    | true   false
5    | false  false
-------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 3

Data that cannot hold NaN or infinity: integers give the same answer everywhere.

<!-- example: table/reference/dataframe/notinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = DataFrame({
      {"a", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}))},
      {"b", Shelf(pluss::make_series(std::vector<std::int64_t>{10, 20, 30, 40, 50, 60}))},
  });

  auto out = x.notinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | true  true
1    | true  true
2    | true  true
3    | true  true
4    | true  true
5    | true  true
-----------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 4

Ask about one feature only.

<!-- example: table/reference/dataframe/notinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto out = x.notinf({"a"});
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
============
     | a    
------------
0    | true 
1    | true 
2    | false
3    | false
4    | true 
5    | true 
------------
[6 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/notinf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.notinf({"nope"});
    std::cout << "notinf: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::notinf: unknown feature 'nope'
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/notinf_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = DataFrame({
      {"a", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}))},
      {"b", Shelf(pluss::make_series(std::vector<std::int64_t>{10, 20, 30, 40, 50, 60}))},
  });
  DataFrame bad;
  try {
    auto out = bad.notinf();
  } catch (const pluss::Error& e) {
    std::cout << "notinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notinf: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::isinf`](isinf.md)
- [`DataFrame::notnan`](notnan.md)
- [`DataFrame::notnull`](notnull.md)
- [`Shelf::notinf`](../shelf/notinf.md): the one-dimensional rule this type delegates to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nfeatures.html">
    <span class="label">Previous</span>
    <span class="title">nfeatures</span>
  </a>
  <a class="next-link" href="notnan.html">
    <span class="label">Next</span>
    <span class="title">notnan</span>
  </a>
</div>

