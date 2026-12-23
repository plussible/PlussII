<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c6559306ce83 -->

# Shelf::dropinf

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::dropinf() const
```

## What It Does

Removes every entry that holds an infinity and returns the rest, in their original order. Nothing is repaired or replaced: the offending entries are simply taken out.

The cells of the other kinds are left exactly as they were. Here is what `dropinf()` does to each kind of cell:

| A cell holding | After `dropinf()` |
|---|---|
| An ordinary number (`1`, `5`) | kept |
| `NaN` | kept |
| `+inf` | removed |
| `-inf` | removed |
| `NULL` (missing) | kept |

It is the exact counterpart of the matching `is...` method: `x.dropinf()` keeps the positions where `x.isinf()` is `false`.

`Shelf` holds the rule: the question is asked of the shelf's numeric payload directly, and the answer is combined with the validity mask so that a missing entry never counts as a value.

- `NULL` is **not** `NaN`: this method does not look at the validity mask. `dropnull` / `fillnull` handle missing cells; `dropinvalid` / `fillinvalid` handle all three kinds at once.
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- Statistics skip `NULL` cells and **do not** skip `NaN`: a `NaN` makes `sum()`, `mean()`, `min()`, `max()`, `median()` and `std()` of its column `NaN`, and `count()` counts it as a value. An infinity propagates the way arithmetic says it should (`sum` of a column holding `+inf` is `+inf`). Use `dropnan()` (or `dropinvalid()`) first when a statistic should ignore them.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

`None`

## Returns

`Shelf`
    A new, shorter shelf holding the entries that were kept, in their original order. A validity mask on the input is carried over to the kept entries.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Remove the entries that hold infinity.

<!-- example: table/reference/shelf/dropinf_1.cpp -->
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

  auto out = x.dropinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  NULL
3  5
ptype: Series
```
<!-- /example -->

### Example 2

`dropnull` and `dropinf` remove different things.

<!-- example: table/reference/shelf/dropinf_2.cpp -->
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

  auto without_missing = x.dropnull();
  auto without_this = x.dropinf();
  std::cout << "dropnull\n";
  std::cout << without_missing << "\n";
  std::cout << "dropinf\n";
  std::cout << without_this << "\n";
  return 0;
}
```

Output

```text
dropnull
0  1
1  NaN
2  inf
3  -inf
4  5
ptype: Series

dropinf
0  1
1  NaN
2  NULL
3  5
ptype: Series
```
<!-- /example -->

### Example 3

Data with nothing to remove comes back unchanged.

<!-- example: table/reference/shelf/dropinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}));

  auto out = x.dropinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
3  4
4  5
5  6
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/dropinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}));
  Shelf bad;
  try {
    auto out = bad.dropinf();
  } catch (const pluss::Error& e) {
    std::cout << "dropinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinf: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isinf`](isinf.md)
- [`Shelf::fillinf`](fillinf.md)
- [`Shelf::dropposinf`](dropposinf.md)
- [`Shelf::dropneginf`](dropneginf.md)
- [`Shelf::dropnan`](dropnan.md)
- [`Shelf::dropinvalid`](dropinvalid.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="dropinvalid.html">
    <span class="label">Next</span>
    <span class="title">dropinvalid</span>
  </a>
</div>

