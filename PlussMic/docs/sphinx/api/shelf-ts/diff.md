<!-- pluss-hand-authored -->

# TimeSeriesAccessor::diff

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::diff(std::int64_t periods = 1) const
```

## What It Does

Computes the absolute period-over-period change of the bound shelf:
`out[i] = x[i] - base[i]`, where `base` is `x` shifted by `periods` (a lag when
`periods > 0`, a lead when `periods < 0`). A position is `NULL` wherever `x[i]` or
`base[i]` is missing. `periods = 0` produces an all-zero result rather than
throwing. Restricted to a numeric `Series` shelf; anything else throws.

- Unlike a [`shift()`](../shelf/shift.md)-based approach you might build by hand,
  `diff()` handles `periods = 0` explicitly by returning all zeros (an identity
  comparison) rather than a shelf of `NULL`.
- A pre-existing missing entry in the source shelf is honored — it produces
  `NULL` in every difference that would otherwise reference it, not just the
  `NULL`s the shift itself introduces at the vacated end. See Example 3.
- Restricted to numeric `Series` payloads; a `Note`/`Timeline`/`TimeIndex` shelf
  throws `"TimeSeriesAccessor::diff: source must be Series"`; a non-numeric
  `Series` throws `"TimeSeriesAccessor::diff: source Series must be numeric"`.

## Parameters

**periods** (`std::int64_t`, default `1`)

The shift distance used to build the comparison base. Positive shifts compare
each position against an earlier one (a lag); negative shifts compare against
a later one (a lead).

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the period-over-period
    absolute difference.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the one-period difference of a numeric shelf.

<!-- example: table/reference/shelf_ts/diff_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().diff(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  10
2  -5
3  15
ptype: Series
```
<!-- /example -->

### Example 2

`periods = 0` produces an all-zero result rather than throwing.

<!-- example: table/reference/shelf_ts/diff_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out2 = load.ts().diff(0);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  0
2  0
3  0
ptype: Series
```
<!-- /example -->

### Example 3

A pre-existing missing entry in the source shelf propagates into every difference that touches it.

<!-- example: table/reference/shelf_ts/diff_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = with_gap.ts().diff(1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  NULL
3  10
ptype: Series
```
<!-- /example -->

### Example 4

A non-numeric shelf throws.

<!-- example: table/reference/shelf_ts/diff_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.ts().diff(1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::diff: source must be Series
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/diff_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().diff(1);
  } catch (const pluss::Error& e) {
    std::cout << "diff: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
diff: TimeSeriesAccessor::diff: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::returns`](returns.md),
  [`TimeSeriesAccessor::log_returns`](log_returns.md): the fractional and
  logarithmic counterparts to this absolute difference.
- [`TimeSeriesAccessor::lag`](lag.md), [`TimeSeriesAccessor::lead`](lead.md): the
  underlying shift this method's comparison base is built from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align_to.html">
    <span class="label">Previous</span>
    <span class="title">align_to</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>

