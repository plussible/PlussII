<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 71422a651e71 -->

# Shelf::mean

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::mean() const
```

## What It Does

Returns the arithmetic mean of every observed (non-missing) value in a numeric
`Series` shelf, as a scalar `ShelfValue`. Missing entries are excluded before
the mean is computed — both from the sum and from the count used to divide it,
so a missing entry never drags the average toward zero. The computation is
carried out in `Float64` (or `Float32` on a non-CPU platform), regardless of
the source dtype, so an integer-dtype shelf still produces a proper fractional
mean rather than a truncated integer result. Restricted to `Series` payloads;
every other kind throws. An empty shelf, or one where every entry is missing,
also throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_dbl()` to extract a clean number instead of streaming the
`ShelfValue` directly.

- Missing entries are excluded from both the numerator and the divisor.
- Always computed in `Float64` (CPU) or `Float32` (off-CPU), regardless of the
  source dtype — an integer shelf's mean is a proper fraction, not a truncated
  integer.
- An empty shelf, or one where every entry is missing, throws `"Shelf::mean
  on an empty (all-null) selection"`.
- Restricted to `Series` payloads; anything else throws `"Shelf::mean is only
  valid for Series payload"`.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar `Float64` (or `Float32` off-CPU) holding the mean of the observed
    values.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Mean of a numeric shelf with no missing entries.

<!-- example: table/reference/shelf/mean_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  auto out = scores.mean();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
20
```
<!-- /example -->

### Example 2

Missing entries are excluded from both the sum and the divisor.

<!-- example: table/reference/shelf/mean_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = with_gap.mean();
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
25
```
<!-- /example -->

### Example 3

A shelf with no observed values throws.

<!-- example: table/reference/shelf/mean_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({10.0, 20.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.mean();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::mean on an empty (all-null) selection
```
<!-- /example -->

### Example 4

Any non-`Series` payload throws.

<!-- example: table/reference/shelf/mean_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.mean();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::mean is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/mean_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.mean();
    std::cout << "mean: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::mean is only valid for Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/mean_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.mean();
  } catch (const pluss::Error& e) {
    std::cout << "mean: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mean: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::sum`](sum.md): the total this method divides by the observed
  count.
- [`Shelf::median`](median.md): the middle value, less sensitive to outliers
  than the mean.
- [`Shelf::std`](std.md) / [`Shelf::var`](var.md): spread around this mean.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="max.html">
    <span class="label">Previous</span>
    <span class="title">max</span>
  </a>
  <a class="next-link" href="median.html">
    <span class="label">Next</span>
    <span class="title">median</span>
  </a>
</div>

