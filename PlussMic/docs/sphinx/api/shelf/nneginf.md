<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 08526cb99cbf -->

# Shelf::nneginf

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
std::int64_t Shelf::nneginf() const
```

## What It Does

Returns how many entries of the shelf are `-inf` entries, as an `int64`.

It is the counting counterpart of the matching `is...` question: `x.nneginf()` equals the number of `true` in `x.isneginf()`.
The four counts `nnull`, `nnan`, `nposinf` and `nneginf` never overlap: a cell is exactly one of missing, `NaN`, `+inf`, `-inf` or ordinary.

- A shelf that cannot hold `NaN` or an infinity (integers, text, timestamps) reports `0` for `nnan`, `nposinf` and `nneginf`.
- For a table-wide report use [`DataFrame::count_kinds`](../dataframe/count_kinds.md).

## Parameters

`None`

## Returns

`std::int64_t`
    The number of entries of that kind.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Count the `-inf` entries.

<!-- example: table/reference/shelf/nneginf_1.cpp -->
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

  auto n = x.nneginf();
  std::cout << "nneginf: " << n << "\n";
  return 0;
}
```

Output

```text
nneginf: 1
```
<!-- /example -->

### Example 2

The four counts never double-count a cell.

<!-- example: table/reference/shelf/nneginf_2.cpp -->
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

  auto total = x.nnull() + x.nnan() + x.nposinf() + x.nneginf();
  std::cout << "not ordinary: " << total << " of " << x.size() << "\n";
  std::cout << "ordinary: " << x.size() - total << "\n";
  return 0;
}
```

Output

```text
not ordinary: 4 of 6
ordinary: 2
```
<!-- /example -->

### Example 3

A shelf that cannot hold NaN or infinity reports `0` for them.

<!-- example: table/reference/shelf/nneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));

  auto n = x.nneginf();
  std::cout << "nneginf: " << n << "\n";
  return 0;
}
```

Output

```text
nneginf: 0
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/nneginf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4, 5, 6}));
  Shelf bad;
  try {
    auto n = bad.nneginf();
  } catch (const pluss::Error& e) {
    std::cout << "nneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nneginf: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::isnull`](isnull.md) / [`isnan`](isnan.md) / [`isinf`](isinf.md): the per-cell questions behind the counts.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nnan.html">
    <span class="label">Previous</span>
    <span class="title">nnan</span>
  </a>
  <a class="next-link" href="nnull.html">
    <span class="label">Next</span>
    <span class="title">nnull</span>
  </a>
</div>

