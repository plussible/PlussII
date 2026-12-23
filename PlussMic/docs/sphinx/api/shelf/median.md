<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 14fdad7dbd52 -->

# Shelf::median

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::median() const
```

## What It Does

Returns the median of every observed (non-missing) value in a numeric `Series`
shelf, as a scalar `ShelfValue` — the middle value when the observed values
are sorted, less sensitive to outliers than [`mean()`](mean.md). For an
even number of observed values, it's the average of the two middle values
(the same linear-interpolation convention [`describe()`'s](describe.md) `50%`
quartile uses). Missing entries are excluded first, exactly like `mean()`. The
computation is carried out in `Float64` (or `Float32` off-CPU), regardless of
the source dtype. Restricted to `Series` payloads; every other kind throws. An
empty shelf, or one where every entry is missing, also throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_dbl()` to extract a clean number instead of streaming the
`ShelfValue` directly.

- Missing entries are excluded before the median is computed.
- Even-length observed sets average their two middle values, using the same
  linear-interpolation convention as `describe()`'s `50%` quartile.
- Always computed in `Float64` (CPU) or `Float32` (off-CPU), regardless of the
  source dtype.
- An empty shelf, or one where every entry is missing, throws
  `"Shelf::median on an empty (all-null) selection"`.
- Restricted to `Series` payloads; anything else throws `"Shelf::median is
  only valid for Series payload"`.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar `Float64` (or `Float32` off-CPU) holding the median of the
    observed values.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Median of an odd-length shelf — the exact middle value.

<!-- example: table/reference/shelf/median_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({1.0, 9.0, 5.0}));
  auto out = scores.median();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 2

Median of an even-length shelf — the average of the two middle values.

<!-- example: table/reference/shelf/median_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores2 = Shelf(pluss::make_series({1.0, 3.0, 5.0, 9.0}));
  auto out2 = scores2.median();
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 3

Missing entries are excluded before finding the median.

<!-- example: table/reference/shelf/median_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({1.0, 100.0, 5.0, 9.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = with_gap.median();
  std::cout << out3.to_dbl();
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 4

A shelf with no observed values throws.

<!-- example: table/reference/shelf/median_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.median();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::median on an empty (all-null) selection
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/median_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.median();
    std::cout << "median: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::median is only valid for Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/median_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores2 = Shelf(pluss::make_series({1.0, 3.0, 5.0, 9.0}));
  Shelf bad;
  try {
    auto out2 = bad.median();
  } catch (const pluss::Error& e) {
    std::cout << "median: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
median: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::mean`](mean.md): the arithmetic average, more sensitive to
  outliers than the median.
- [`Shelf::percentiles`](percentiles.md): the median is exactly the `0.5`
  percentile computed by this method's more general sibling.
- [`Shelf::describe`](describe.md): reports this method's result as part of a
  wider numeric summary.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mean.html">
    <span class="label">Previous</span>
    <span class="title">mean</span>
  </a>
  <a class="next-link" href="min.html">
    <span class="label">Next</span>
    <span class="title">min</span>
  </a>
</div>

