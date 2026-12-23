<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 80dfd912c8d6 -->

# Shelf::var

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::var(bool unbiased = true) const
ShelfValue Shelf::var(const StatisticOptions& options) const
```

## What It Does

Returns the variance of every observed (non-missing) value in a numeric
`Series` shelf, as a scalar `ShelfValue`. There are two overloads, and they
handle an insufficient sample differently:

- **`var(unbiased)`**: the simple form. `unbiased = true` (the default)
  computes the **sample** variance (dividing by `n - 1`, Bessel's correction);
  `unbiased = false` computes the **population** variance (dividing by `n`).
  An empty shelf, or one where every entry is missing, **throws**.
- **`var(options)`**: the general form, taking a `StatisticOptions{ddof,
  min_count}`. `ddof` (delta degrees of freedom) generalizes the divisor to
  `n - ddof` — `ddof = 1` matches `unbiased = true`, `ddof = 0` matches
  `unbiased = false`, and any other non-negative value is accepted too.
  Instead of throwing when the observed count is too small, this overload
  **returns a missing (`NULL`) result** if the observed count is below
  `min_count` (and always below `ddof + 1`, since a divisor of `0` or less
  would be undefined).

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_dbl()` for a clean number instead of streaming the
`ShelfValue` directly.

- Missing entries are excluded before computing, in both overloads.
- The `unbiased`-form throws on an empty/all-missing selection; the
  `options`-form returns `NULL` below `min_count` instead of throwing —
  choose whichever failure mode fits your code.
- `ddof = 1` (the `options`-form's default) matches `unbiased = true`; `ddof =
  0` matches `unbiased = false`.
- Restricted to `Series` payloads; anything else throws `"Shelf::var is only
  valid for Series payload"`.

## Parameters

**unbiased** (`bool`, default `true`)

`true`: sample variance (`n - 1` divisor). `false`: population variance
(`n` divisor).

**options** (`StatisticOptions`)

`ddof` (default `1`): the divisor is `n - ddof`. `min_count` (default
`1`): the smallest observed count still considered valid; below it, the
result is `NULL` rather than a thrown error.

## Returns

`ShelfValue`
    A scalar `Float64` (or `Float32` off-CPU) holding the variance.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sample variance (the default) — divides by `n - 1`.

<!-- example: table/reference/shelf/var_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out = values.var();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
6.66667
```
<!-- /example -->

### Example 2

Population variance — divides by `n` instead.

<!-- example: table/reference/shelf/var_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  auto out2 = values.var(false);
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 3

The `unbiased`-form throws on an empty (all-missing) selection.

<!-- example: table/reference/shelf/var_3.cpp -->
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
    auto bad = all_missing.var();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::var on an empty (all-null) selection
```
<!-- /example -->

### Example 4

The `StatisticOptions`-form returns `NULL` instead of throwing when the observed count is below `min_count` — but note that streaming a `ShelfValue` (or reading `.to_dbl()`) does **not** by itself tell you whether the result is valid. Check validity through `.shelf()` first.

<!-- example: table/reference/shelf/var_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({10.0, 20.0}));
  auto out4 = small.var(StatisticOptions{.ddof = 1, .min_count = 5});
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

<!-- example: table/reference/shelf/var_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.var();
    std::cout << "var: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::var is only valid for Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/var_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}));
  Shelf bad;
  try {
    auto out2 = bad.var(false);
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
var: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::std`](std.md): the square root of this method's result.
- [`Shelf::se`](se.md): the standard error of the mean, built on the same
  variance computation.
- [`Shelf::mean`](mean.md): the center this method measures spread around.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="value.html">
    <span class="label">Previous</span>
    <span class="title">value</span>
  </a>
  <a class="next-link" href="view.html">
    <span class="label">Next</span>
    <span class="title">view</span>
  </a>
</div>

