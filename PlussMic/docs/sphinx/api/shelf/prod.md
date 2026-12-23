<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e8792d211edb -->

# Shelf::prod

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::prod() const
```

## What It Does

Returns the product of every observed (non-missing) value in a numeric `Series`
shelf, as a scalar `ShelfValue` — the multiplicative counterpart to
[`sum()`](sum.md). Missing entries are excluded before the product is computed,
not treated as `1`. Restricted to `Series` payloads; every other kind throws. A
shelf whose every entry is missing (or that is empty) also throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — streaming the
result directly prints its diagnostic form, not a bare number; use `.to_dbl()`
(as every example below does) for a clean scalar.

- Missing entries are excluded before multiplying — never treated as `1`.
- An empty shelf, or one where every entry is missing, throws `"Shelf::prod on
  an empty (all-null) selection"`.
- Restricted to `Series` payloads; anything else throws `"Shelf::prod is only
  valid for Series payload"`.

## Parameters

`None`

## Returns

`ShelfValue`
    A scalar wrapping the product, in the source `Series`'s own numeric dtype
    (or its promoted equivalent).

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Multiply every observed value together.

<!-- example: table/reference/shelf/prod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto factors = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  auto out = factors.prod();
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
24
```
<!-- /example -->

### Example 2

Missing entries are excluded before multiplying, not treated as `1`.

<!-- example: table/reference/shelf/prod_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({2.0, 3.0, 4.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = with_gap.prod();
  std::cout << out2.to_dbl();
  return 0;
}
```

Output

```text
8
```
<!-- /example -->

### Example 3

A shelf with no observed values throws.

<!-- example: table/reference/shelf/prod_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({2.0, 3.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  try {
    auto bad = all_missing.prod();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::prod on an empty (all-null) selection
```
<!-- /example -->

### Example 4

Any non-`Series` payload throws.

<!-- example: table/reference/shelf/prod_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.prod();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::prod is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/prod_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.prod();
    std::cout << "prod: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::prod is only valid for Series payload
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/prod_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto factors = Shelf(pluss::make_series({2.0, 3.0, 4.0}));
  Shelf bad;
  try {
    auto out = bad.prod();
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::sum`](sum.md): the additive counterpart, including the note on how
  `ShelfValue` prints.
- [`Shelf::cumprod`](cumprod.md): the running product at every position,
  instead of one final total.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pow.html">
    <span class="label">Previous</span>
    <span class="title">pow</span>
  </a>
  <a class="next-link" href="ptype.html">
    <span class="label">Next</span>
    <span class="title">ptype</span>
  </a>
</div>

