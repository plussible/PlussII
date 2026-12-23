<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0d5893de0121 -->

# Shelf::any

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::any(bool skipnull = true) const
```

## What It Does

Returns whether **at least one** entry in a `Bool` `Series` shelf is `true` —
a scalar existence test. Restricted to `Bool` `Series` payloads; any other kind
or dtype throws. With a validity mask present, missing entries are excluded
from consideration entirely (their underlying stored value, whatever it happens
to be, never contributes to the result) — `skipnull = false` combined with a
validity mask throws instead of attempting to define what "missing counts as
true or false" should mean.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_str()` to print a clean `"true"`/`"false"` instead of streaming
the `ShelfValue` directly.

- Missing entries are always excluded from consideration when a validity mask
  is present — their raw stored value never contributes.
- `skipnull = false` with a validity mask throws `"Shelf::any(skipnull=false)
  is not supported for nullable Bool Series payload"`.
- Restricted to `Bool` `Series`; a non-`Series` kind throws `"Shelf::any is
  only valid for Series payload"`, and a non-`Bool` `Series` throws
  `"Shelf::any is only valid for Bool Series payload"`.

## Parameters

**skipnull** (`bool`, default `true`)

Must stay `true` when the shelf has a validity mask — missing entries are
always excluded from the reduction when a mask is present. `skipnull =
false` together with a validity mask throws.

## Returns

`ShelfValue`
    A scalar `Bool`: `true` if any observed entry is `true`, `false` otherwise
    (including for an all-`false` or entirely-missing shelf).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

At least one `true` value makes the result `true`.

<!-- example: table/reference/shelf/any_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  auto out = flags.any();
  std::cout << out.to_str();
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A missing entry is excluded, even if its underlying stored value happens to be `true` — it never spuriously flips the result.

<!-- example: table/reference/shelf/any_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{false, true, false}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = masked.any();
  std::cout << out2.to_str();
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

`skipnull = false` together with a validity mask throws.

<!-- example: table/reference/shelf/any_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{false, true, false}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  try {
    auto bad = masked.any(false);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::any(skipnull=false) is not supported for nullable Bool Series payload
```
<!-- /example -->

### Example 4

Restricted to `Bool` `Series` — any other dtype or payload kind throws.

<!-- example: table/reference/shelf/any_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 0.0}));
  try {
    auto bad = numbers.any();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::any is only valid for Bool Series payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    auto out = bad.any();
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::all`](all.md): require every entry to be `true`, instead of just
  one.
- [`Shelf::count`](count.md): count `true`/`false` entries instead of a
  single existence test.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="all.html">
    <span class="label">Previous</span>
    <span class="title">all</span>
  </a>
  <a class="next-link" href="append.html">
    <span class="label">Next</span>
    <span class="title">append</span>
  </a>
</div>

