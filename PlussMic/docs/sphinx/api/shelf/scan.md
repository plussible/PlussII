<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b62ccc07ba38 -->

# Shelf::scan

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::scan(ScanStatistic statistic, bool skip_nulls = true) const
```

## What It Does

Computes a **running** (cumulative) statistic down the shelf — the value at
each position reflects every observed entry up to and including it, not just
that position alone. [`cumsum()`](cumsum.md), [`cumprod()`](cumprod.md),
[`cummin()`](cummin.md), and [`cummax()`](cummax.md) are thin wrappers around
this method for each `ScanStatistic`; this page documents the shared mechanics
all four rely on. Restricted to numeric `Series` payloads; every other kind or
dtype throws.

```{note} the throw message always says "Shelf::scan"
`cumsum()`/`cumprod()`/`cummin()`/`cummax()` each delegate straight to
`scan(...)`, passing the literal string `"Shelf::scan"` as the error context —
so calling any of the four wrapper methods on a non-numeric shelf throws
`"Shelf::scan: expected a real numeric Series Shelf"`, not a message naming
the specific method you actually called.
```

Internally, missing entries are first replaced with the operation's
**identity element** before the running computation runs — `0` for `Sum`, `1`
for `Product`, `+∞` for `Minimum`, `-∞` for `Maximum` — so a missing entry
never resets or corrupts the running value for the positions after it. What
happens to *that position's own* output value is then controlled separately by
`skip_nulls`:

- **`skip_nulls = true`** (the default): each output position's validity
  mirrors its *own* input position — a position that was missing in the input
  stays missing in the output, but the running computation for every
  **later** position still correctly includes whatever value came before it
  (accumulated through the identity-substituted missing spot).
- **`skip_nulls = false`**: once any position is missing, **every position
  after it** becomes missing too — the missing entry "poisons" the running
  computation forward, even though the identity-substituted arithmetic
  underneath is still technically well-defined. This matches the common
  spreadsheet convention that a running total is undefined once a gap
  appears in the input, unless you explicitly ask to skip past it.

- Missing entries are substituted with the operation's identity element before
  the running computation runs, so later positions' values are always
  arithmetically correct underneath — `skip_nulls` only controls which
  positions are *displayed* as missing, not what gets computed.
- `skip_nulls = false` propagates missingness forward from the first gap
  onward, matching the common "undefined once a gap appears" convention.
- Restricted to numeric `Series` payloads; anything else throws
  `"Shelf::scan: expected a real numeric Series Shelf"` — this exact message,
  regardless of whether you call `scan()` directly or through `cumsum()`
  /`cumprod()`/`cummin()`/`cummax()`.

## Parameters

**statistic** (`ScanStatistic`)

Which running computation to perform: `Sum`, `Product`, `Minimum`, or
`Maximum`.

**skip_nulls** (`bool`, default `true`)

`true`: a missing input position stays missing in the output, but later
positions' running values are unaffected. `false`: a missing input
position makes every subsequent output position missing too.

## Returns

`Shelf`
    A shelf the same length as the source, holding the running statistic at
    each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Running sum with `skip_nulls = true` (the default) — the missing position stays missing, but the run continues correctly underneath it.

<!-- example: table/reference/shelf/scan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out = readings.scan(ScanStatistic::Sum);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  NULL
2  40
3  80
ptype: Series
```
<!-- /example -->

### Example 2

The same input with `skip_nulls = false` — the missing position poisons every position after it.

<!-- example: table/reference/shelf/scan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = readings.scan(ScanStatistic::Sum, false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  NULL
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Restricted to numeric `Series` payloads — the throw message always reads `"Shelf::scan"`.

<!-- example: table/reference/shelf/scan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.scan(ScanStatistic::Sum);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::scan: expected a real numeric Series Shelf
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/scan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  Shelf bad;
  try {
    auto out2 = bad.scan(ScanStatistic::Sum, false);
  } catch (const pluss::Error& e) {
    std::cout << "scan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scan: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::cumsum`](cumsum.md), [`Shelf::cumprod`](cumprod.md),
  [`Shelf::cummin`](cummin.md), [`Shelf::cummax`](cummax.md): the four
  fixed-statistic wrappers around this method.
- [`Shelf::sum`](sum.md), [`Shelf::prod`](prod.md), [`Shelf::min`](min.md),
  [`Shelf::max`](max.md): the single-final-value counterparts, rather than a
  running value at every position.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample.html">
    <span class="label">Previous</span>
    <span class="title">sample</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>

