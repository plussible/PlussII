<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a5e61ce2fb2 -->

# Shelf::all

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::all(bool skipnull = true) const
```

## What It Does

Returns whether **every** entry in a `Bool` `Series` shelf is `true` — the
scalar universal-truth counterpart to [`any()`](any.md). Restricted to `Bool`
`Series` payloads; any other kind or dtype throws. With a validity mask
present, missing entries are excluded from consideration entirely (their
underlying stored value, whatever it happens to be, never contributes to the
result) — `skipnull = false` combined with a validity mask throws.

See [`Shelf::sum`'s note on printing a `ShelfValue`](sum.md) — every example
below uses `.to_str()` to print a clean `"true"`/`"false"` instead of streaming
the `ShelfValue` directly.

- Missing entries are always excluded from consideration when a validity mask
  is present — their raw stored value never contributes.
- An empty or entirely-missing shelf reports `true` (vacuous truth), not
  `false`.
- `skipnull = false` with a validity mask throws `"Shelf::all(skipnull=false)
  is not supported for nullable Bool Series payload"`.
- Restricted to `Bool` `Series`; a non-`Series` kind throws `"Shelf::all is
  only valid for Series payload"`, and a non-`Bool` `Series` throws
  `"Shelf::all is only valid for Bool Series payload"`.

## Parameters

**skipnull** (`bool`, default `true`)

Must stay `true` when the shelf has a validity mask — missing entries are
always excluded from the reduction when a mask is present. `skipnull =
false` together with a validity mask throws.

## Returns

`ShelfValue`
    A scalar `Bool`: `true` only if every observed entry is `true` (an empty or
    entirely-missing shelf reports `true` — vacuously, there's no observed
    `false` to disprove it).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One `false` value makes the result `false`.

<!-- example: table/reference/shelf/all_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  auto out = flags.all();
  std::cout << out.to_str();
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

A missing entry is excluded, even if its underlying stored value happens to be `false` — it never spuriously breaks the result.

<!-- example: table/reference/shelf/all_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{true, false, true}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out2 = masked.all();
  std::cout << out2.to_str();
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

`skipnull = false` together with a validity mask throws.

<!-- example: table/reference/shelf/all_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series(std::vector<bool>{true, false, true}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  try {
    auto bad = masked.all(false);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::all(skipnull=false) is not supported for nullable Bool Series payload
```
<!-- /example -->

### Example 4

Restricted to `Bool` `Series` — any other dtype or payload kind throws.

<!-- example: table/reference/shelf/all_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto numbers = Shelf(pluss::make_series({1.0, 0.0}));
  try {
    auto bad = numbers.all();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::all is only valid for Bool Series payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/all_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series(std::vector<bool>{true, false, true}));
  Shelf bad;
  try {
    auto out = bad.all();
  } catch (const pluss::Error& e) {
    std::cout << "all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
all: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::any`](any.md): require only one entry to be `true`, instead of
  every entry.
- [`Shelf::count`](count.md): count `true`/`false` entries instead of a
  single universal-truth test.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align.html">
    <span class="label">Previous</span>
    <span class="title">align</span>
  </a>
  <a class="next-link" href="any.html">
    <span class="label">Next</span>
    <span class="title">any</span>
  </a>
</div>

