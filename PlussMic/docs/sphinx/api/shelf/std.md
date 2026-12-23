<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b775e167e892 -->

# Shelf::std

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::std(bool unbiased = true) const
ShelfValue Shelf::std(const StatisticOptions& options) const
```

## What It Does

Returns the standard deviation of every observed (non-missing) value in a
numeric `Series` shelf — the square root of [`var()`](var.md)'s result, with
the exact same overload split and failure-mode difference:

- **`std(unbiased)`**: `unbiased = true` (the default) computes the sample
  standard deviation (`n - 1` divisor underneath); `unbiased = false` computes
  the population standard deviation (`n` divisor). An empty shelf, or one
  where every entry is missing, **throws**.
- **`std(options)`**: takes a `StatisticOptions{ddof, min_count}`. Instead of
  throwing on an insufficient sample, this overload returns a result marked
  *invalid* (see the important caveat below) when the observed count is below
  `min_count`.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_dbl()` for a clean number, and the note there also covers the
"invalid `ShelfValue` still prints a number" trap that Example 4 below runs
into.

- Missing entries are excluded before computing, in both overloads.
- The `unbiased`-form throws on an empty/all-missing selection; the
  `options`-form returns an invalid result below `min_count` instead of
  throwing.
- `ddof = 1` (the `options`-form's default) matches `unbiased = true`; `ddof =
  0` matches `unbiased = false`.
- Restricted to `Series` payloads; anything else throws `"Shelf::std is only
  valid for Series payload"`.

## Parameters

**unbiased** (`bool`, default `true`)

`true`: sample standard deviation (`n - 1` divisor underneath). `false`:
population standard deviation (`n` divisor underneath).

**options** (`StatisticOptions`)

`ddof` (default `1`): the divisor underneath is `n - ddof`. `min_count`
(default `1`): the smallest observed count still considered valid; below
it, the result is marked invalid rather than thrown.

## Returns

`ShelfValue`
    A scalar `Float64` (or `Float32` off-CPU) holding the standard deviation.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sample standard deviation (the default).

<!-- example: table/reference/shelf/std_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out = values.std();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
2.58199
```
<!-- /example -->

### Example 2

Population standard deviation.

<!-- example: table/reference/shelf/std_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out2 = values.std(false);
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
2.23607
```
<!-- /example -->

### Example 3

The `unbiased`-form throws on an empty (all-missing) selection.

<!-- example: table/reference/shelf/std_3.cpp -->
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
    auto bad = all_missing.std();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::std on an empty (all-null) selection
```
<!-- /example -->

### Example 4

The `StatisticOptions`-form returns an invalid result below `min_count`, rather than throwing — check the scalar validity mask, not the number itself.

<!-- example: table/reference/shelf/std_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({10.0, 20.0}));
  auto out4 = small.std(StatisticOptions{.ddof = 1, .min_count = 5});
  std::cout << out4.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/std_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.std();
    std::cout << "std: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::std is only valid for Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/std_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  Shelf bad;
  try {
    auto out2 = bad.std(false);
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::var`](var.md): the variance this method takes the square root of.
- [`Shelf::se`](se.md): the standard error of the mean, a related but
  distinct spread measure.
- [`Shelf::describe`](describe.md): reports `std` as part of a wider numeric
  summary.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="starts.html">
    <span class="label">Previous</span>
    <span class="title">starts</span>
  </a>
  <a class="next-link" href="strip.html">
    <span class="label">Next</span>
    <span class="title">strip</span>
  </a>
</div>

