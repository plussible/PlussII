<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eb85ae3c904b -->

# Shelf::interp

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::interp(std::int64_t limit = -1) const
```

## What It Does

Fills missing numeric values by **linear interpolation** between the nearest
valid value before and after each gap — unlike [`ffill()`](ffill.md)/
[`bfill()`](bfill.md), which copy an edge value verbatim, `interp()` computes a
value proportional to each missing position's place within the gap. For a gap of
length `g` between a valid value `left` at position `p` and a valid value
`right` at position `p + g + 1`, the missing entry at `p + k` (for `k` from `1`
to `g`) becomes `left + (right - left) * (k / (g + 1))` — an even linear ramp
between the two anchors.

Only **interior** gaps (bounded by a valid value on both sides) are filled. A
leading run of missing values (nothing valid before it) and a trailing run
(nothing valid after it) are left untouched — there's no second anchor to
interpolate toward. Restricted to numeric `Series` payloads only; every other
kind throws.

- Interior gaps only — leading and trailing missing runs are never filled,
  matching the "no anchor on one side" limitation of `ffill()`/`bfill()`.
- The interpolated value at a given position depends only on the gap's two
  anchors and that position's place within the full gap — `limit` truncates
  *how far* the fill reaches, not the values computed.
- `limit` must be `-1` or `>= 0`; anything else throws `"Shelf::interp: limit
  must be -1 or >= 0"`.
- Numeric `Series` only; any other payload kind throws `"Shelf::interp is only
  valid for numeric Series payload"`.

## Parameters

**limit** (`std::int64_t`, default `-1`)

Maximum number of consecutive missing positions to fill per gap, counted from
the left anchor forward — the same convention as [`ffill()`](ffill.md)'s
`limit`. `-1` means unlimited (fill the entire gap). Must be `-1` or `>= 0`,
or it throws.

## Returns

`Shelf`
    A new shelf with eligible interior gaps interpolated. A shelf with no
    missing values, or `limit == 0`, or an empty shelf, is returned unchanged.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

A gap of two between `10.0` and `40.0` fills with an even linear ramp: `20.0`, `30.0`.

<!-- example: table/reference/shelf/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = Shelf(pluss::make_series({
      10.0,
      0.0,
      0.0,
      40.0,
      50.0}), pluss::make_series(std::vector<bool>{true, false, false, true, true}));
  auto out = readings.interp();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  40
4  50
ptype: Series
```
<!-- /example -->

### Example 2

`limit = 1` fills only the first missing position of the gap (counted from the left anchor forward) — the rest of the gap stays missing.

<!-- example: table/reference/shelf/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({
      10.0,
      0.0,
      0.0,
      40.0,
      50.0}), pluss::make_series(std::vector<bool>{true, false, false, true, true}));
  auto out2 = readings.interp(1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  NULL
3  40
4  50
ptype: Series
```
<!-- /example -->

### Example 3

A leading gap (nothing valid before it) is left untouched — there's no left anchor to interpolate from.

<!-- example: table/reference/shelf/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading = Shelf(pluss::make_series({
      0.0,
      0.0,
      30.0}), pluss::make_series(std::vector<bool>{false, false, true}));
  auto out3 = leading.interp();
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  30
ptype: Series
```
<!-- /example -->

### Example 4

Restricted to numeric `Series` — a `Note`-kind shelf throws.

<!-- example: table/reference/shelf/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.interp();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::interp is only valid for numeric Series payload
```
<!-- /example -->

### Example 5

`NaN` is not missing: mark it missing first to interpolate across it.

<!-- example: table/reference/shelf/interp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  auto sensor = Shelf(pluss::make_series({1.0, nan, nan, 4.0, 5.0}));

  // A NaN is a value, not a missing entry, so interp() leaves it where it is.
  auto untouched = sensor.interp();
  std::cout << untouched << "\n";

  // To fill across NaN holes, mark them missing first (an entry that is already missing stays missing).
  auto marked = Shelf(sensor.as_series(), sensor.notnull().land(sensor.notnan()).as_series());
  auto filled = marked.interp();
  std::cout << filled << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  NaN
3  4
4  5
ptype: Series

0  1
1  2
2  3
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 6

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/interp_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.interp();
    std::cout << "interp: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::interp is only valid for numeric Series payload
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/interp_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto leading = Shelf(pluss::make_series({
      0.0,
      0.0,
      30.0}), pluss::make_series(std::vector<bool>{false, false, true}));
  Shelf bad;
  try {
    auto out3 = bad.interp();
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ffill`](ffill.md) / [`Shelf::bfill`](bfill.md): fill gaps by copying
  an edge value instead of interpolating.
- [`Shelf::fillnull`](fillnull.md): fill every missing entry with one fixed
  value.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info_string.html">
    <span class="label">Previous</span>
    <span class="title">info_string</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>

