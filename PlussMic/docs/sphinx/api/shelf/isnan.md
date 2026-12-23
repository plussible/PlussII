<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 20d67fae2d88 -->

# Shelf::isnan

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::isnan() const
```

## What It Does

Returns a Bool result of the same shape as the input that is `true` wherever a cell holds a `NaN`. The answer is about the **value** in the cell: a missing cell has no value, so it is never a `NaN` and never infinite.

Three different things can sit in a numeric cell, and PlussMic keeps them apart on purpose:

| A cell can be | It means | Ask about it with |
|---|---|---|
| `NULL` | no value was recorded (the validity mask says so) | `isnull`, `notnull`, `dropnull`, `fillnull` |
| `NaN` | a value that is not a number: `0/0`, `x % 0`, `sqrt(-1)` | `isnan`, `notnan`, `dropnan`, `fillnan` |
| `+inf` / `-inf` | a value that is unbounded: `5/0`, `log(0)`, overflow | `isinf`, `notinf`, `isposinf`, `isneginf`, `dropinf`, `dropposinf`, `dropneginf`, `fillinf`, `fillposinf`, `fillneginf` |
| any of the three | not an ordinary number | `invalid`, `dropinvalid`, `fillinvalid` |

`isnan()` answers one precise question. Here is what it says for each kind of cell:

| A cell holding | `isnan()` |
|---|---|
| An ordinary number (`1`, `5`) | `false` |
| `NaN` | `true` |
| `+inf` | `false` |
| `-inf` | `false` |
| `NULL` (missing) | `false` |

`Shelf` holds the rule: the question is asked of the shelf's numeric payload directly, and the answer is combined with the validity mask so that a missing entry never counts as a value.

- `NULL` is **not** `NaN`. A missing cell has no value, so `isnan`/`isinf`/`isposinf`/`isneginf` are `false` for it and the `not...` forms are `true`. Ask `isnull` for missing cells and `invalid` for "missing or not an ordinary number".
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- Statistics skip `NULL` cells and **do not** skip `NaN`: a `NaN` makes `sum()`, `mean()`, `min()`, `max()`, `median()` and `std()` of its column `NaN`, and `count()` counts it as a value. An infinity propagates the way arithmetic says it should (`sum` of a column holding `+inf` is `+inf`). Use `dropnan()` (or `dropinvalid()`) first when a statistic should ignore them.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

`None`

## Returns

`Shelf`
    A Bool shelf with one entry per entry of the input. Display labels are kept. It has no validity mask: a `NULL` entry is an ordinary `false` (or `true` for the `not...` methods), never `NULL`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mark every entry that holds a `NaN`, in data that holds all four kinds of cell.

<!-- example: table/reference/shelf/isnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = Shelf(values, present);

  auto out = x.isnan();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  false
4  false
5  false
ptype: Series
```
<!-- /example -->

### Example 2

Ask the three questions on the same data, side by side.

<!-- example: table/reference/shelf/isnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = Shelf(values, present);

  auto missing = x.isnull();
  auto asked = x.isnan();
  auto either = x.invalid();
  std::cout << "isnull\n";
  std::cout << missing << "\n";
  std::cout << "isnan\n";
  std::cout << asked << "\n";
  std::cout << "invalid\n";
  std::cout << either << "\n";
  return 0;
}
```

Output

```text
isnull
0  false
1  false
2  false
3  false
4  true
5  false
ptype: Series

isnan
0  false
1  true
2  false
3  false
4  false
5  false
ptype: Series

invalid
0  false
1  true
2  true
3  true
4  true
5  false
ptype: Series
```
<!-- /example -->

### Example 3

Data that cannot hold NaN or infinity: integers give the same answer everywhere.

<!-- example: table/reference/shelf/isnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));

  auto out = x.isnan();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
5  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/isnan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));
  Shelf bad;
  try {
    auto out = bad.isnan();
  } catch (const pluss::Error& e) {
    std::cout << "isnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnan: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::notnan`](notnan.md)
- [`Shelf::isinf`](isinf.md)
- [`Shelf::isnull`](isnull.md)
- [`Shelf::invalid`](invalid.md)
- [`Shelf::dropnan`](dropnan.md)
- [`Shelf::fillnan`](fillnan.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isinf.html">
    <span class="label">Previous</span>
    <span class="title">isinf</span>
  </a>
  <a class="next-link" href="isneginf.html">
    <span class="label">Next</span>
    <span class="title">isneginf</span>
  </a>
</div>

