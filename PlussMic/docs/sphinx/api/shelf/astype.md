<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 825c5c165e00 -->

# Shelf::astype

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::astype(pluss::codem::ScalarType dtype) const
```

## What It Does

Converts a shelf to a different concrete scalar dtype, staying on the `Shelf` surface
throughout — a thin, single-argument shorthand for
[`cast(options).series()`](cast.md) with `options.series_dtype = dtype`. Works from any
payload kind: a `Series`-kind shelf simply reinterprets its values at the new dtype;
`Note`-, `Timeline`-, and `TimeIndex`-kind shelves first parse or convert to numeric
before landing at the requested dtype, following the same rules described on
[`cast()`](cast.md)'s page (including that page's important callout about
`ShelfCastOptions::invalid` only actually taking effect for the `Timeline` target — an
`astype()` call on unparseable `Note` text never throws, it silently produces `NULL`).

- A thin shorthand for [`cast(options).series()`](cast.md) with `options.series_dtype`
  set — see that page for the full conversion rules per source payload kind.
- Works from any payload kind, not just `Series` — `Note`/`Timeline`/`TimeIndex` sources
  are converted to numeric first.
- Takes no `ShelfCastOptions`, so there's no way to request "throw on unparseable text"
  through this method — use [`cast()`](cast.md) directly if you need that.

## Parameters

**dtype** (`pluss::codem::ScalarType`)

The target scalar dtype — for example `pluss::codem::ScalarType::Bool`,
`Int64`, or `Float64`. Choose the smallest dtype that still supports whatever
downstream operation you plan to run.

## Returns

`Shelf`
    A new `Series`-kind shelf holding the converted values. The row validity mask is
    preserved (or, for `Note`-kind sources, extended to mark unparseable entries `NULL`).

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Convert a `0`/`1` numeric shelf into a boolean shelf.

<!-- example: table/reference/shelf/astype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto flags = Shelf(pluss::make_series({1.0, 0.0, 1.0}));

  auto out = flags.astype(pluss::codem::ScalarType::Bool);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 2

`astype()` also works starting from a `Note`-kind shelf — it parses the text first, exactly like [`cast(...).series()`](cast.md) would.

<!-- example: table/reference/shelf/astype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto texts = Shelf(pluss::make_note({"1", "2", "3"}));

  auto out = texts.astype(pluss::codem::ScalarType::Int64);
  std::cout << out << "\n";
  std::cout << out.dtype();
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series

int64
```
<!-- /example -->

### Example 3

Unparseable `Note` text becomes `NULL`, not a throw — `astype()` has no `ShelfCastOptions` to configure that behavior, so it always takes the "silently null" path.

<!-- example: table/reference/shelf/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"4", "oops", "6"}));

  auto out = messy.astype(pluss::codem::ScalarType::Int64);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  4
1  NULL
2  6
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/astype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto messy = Shelf(pluss::make_note({"4", "oops", "6"}));
  Shelf bad;
  try {
    auto out = bad.astype(pluss::codem::ScalarType::Int64);
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::cast`](cast.md): the full, options-configurable casting accessor this method
  is a shorthand for.
- [`Shelf::as_series`](as_series.md): drop to the raw `Series` payload for lower-level
  numeric control instead of converting dtype.
- [`DataFrame::astype`](../dataframe/astype.md): the same conversion, applied to several
  frame features at once.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_timeline.html">
    <span class="label">Previous</span>
    <span class="title">as_timeline</span>
  </a>
  <a class="next-link" href="between.html">
    <span class="label">Next</span>
    <span class="title">between</span>
  </a>
</div>

