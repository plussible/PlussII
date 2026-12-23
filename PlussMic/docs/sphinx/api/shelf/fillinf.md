<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 97f4f0723469 -->

# Shelf::fillinf

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::fillinf(double value) const
```

## What It Does

Returns the same structure with every infinity cell replaced by `value`. The shape does not change: nothing is removed, only replaced.

Here is what `fillinf(value)` does to each kind of cell:

| A cell holding | After `fillinf(value)` |
|---|---|
| An ordinary number (`1`, `5`) | unchanged |
| `NaN` | unchanged |
| `+inf` | `value` |
| `-inf` | `value` |
| `NULL` (missing) | `NULL` (unchanged) |

A missing cell is never filled by this method, because a missing cell holds no infinity to replace; use `fillnull` for that.

`Shelf` holds the rule: the question is asked of the shelf's numeric payload directly, and the answer is combined with the validity mask so that a missing entry never counts as a value.

- `NULL` is **not** `NaN`: this method does not look at the validity mask. `dropnull` / `fillnull` handle missing cells; `dropinvalid` / `fillinvalid` handle all three kinds at once.
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

**value** (`double`)

    The number written into every matching cell.

## Returns

`Shelf`
    A shelf of the same length; the matching entries hold `value`. A validity mask on the input is kept, so `NULL` entries stay `NULL`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Replace every infinity with `999.0`.

<!-- example: table/reference/shelf/fillinf_1.cpp -->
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

  auto out = x.fillinf(999.0);
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  999
3  999
4  NULL
5  5
ptype: Series
```
<!-- /example -->

### Example 2

A fill never invents a value for a missing cell.

<!-- example: table/reference/shelf/fillinf_2.cpp -->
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

  auto out = x.fillinf(999.0);
  auto still_null = out.isnull();
  std::cout << out << "\n";
  std::cout << "isnull\n";
  std::cout << still_null << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  999
3  999
4  NULL
5  5
ptype: Series

isnull
0  false
1  false
2  false
3  false
4  true
5  false
ptype: Series
```
<!-- /example -->

### Example 3

Give each kind its own value by chaining the fills.

<!-- example: table/reference/shelf/fillinf_3.cpp -->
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

  auto out = x.fillnull(0.0).fillnan(-1.0).fillposinf(100.0).fillneginf(-100.0);
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  1
1  -1
2  100
3  -100
4  0
5  5
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/fillinf_4.cpp -->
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
  Shelf bad;
  try {
    auto out = bad.fillinf(999.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillinf: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isinf`](isinf.md)
- [`Shelf::dropinf`](dropinf.md)
- [`Shelf::fillposinf`](fillposinf.md)
- [`Shelf::fillneginf`](fillneginf.md)
- [`Shelf::fillnan`](fillnan.md)
- [`Shelf::fillinvalid`](fillinvalid.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="fillinvalid.html">
    <span class="label">Next</span>
    <span class="title">fillinvalid</span>
  </a>
</div>

