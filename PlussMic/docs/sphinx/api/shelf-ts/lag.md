<!-- pluss-hand-authored -->

# TimeSeriesAccessor::lag

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::lag(std::int64_t periods = 1) const
```

## What It Does

Shifts the bound shelf `periods` positions forward: `out[i] = x[i - periods]` where
that index is in bounds, `NULL` otherwise. A negative `periods` delegates to
[`lead()`](lead.md) with the sign flipped — `lag(-periods)` and `lead(periods)` are the
same operation. Restricted to a numeric `Series` shelf; anything else throws.

- `lag(periods)` with a negative `periods` is exactly `lead(-periods)` — the two
  methods share one implementation, differing only in shift direction.
- Equivalent to [`Shelf::shift(periods)`](../shelf/shift.md) for a numeric `Series`
  shelf — vacated positions become `NULL`, values shifted past the far edge are
  dropped, not wrapped around.
- A pre-existing missing entry in the source shelf is honored, not just the
  `NULL`s the shift itself introduces — see Example 3.
- Restricted to numeric `Series` payloads; a `Note`/`Timeline`/`TimeIndex` shelf
  throws `"TimeSeriesAccessor::lag: source must be Series"`; a non-numeric `Series`
  throws `"TimeSeriesAccessor::lag: source Series must be numeric"`.

## Parameters

**periods** (`std::int64_t`, default `1`)

The number of positions to shift forward. Negative values behave as
[`lead(-periods)`](lead.md) instead.

## Returns

`Shelf`
    A new shelf, same length as the bound source, shifted by `periods` positions.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lag a numeric shelf by one position.

<!-- example: table/reference/shelf_ts/lag_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().lag(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  10
2  20
3  15
ptype: Series
```
<!-- /example -->

### Example 2

A negative `periods` behaves like `lead()` with the sign flipped.

<!-- example: table/reference/shelf_ts/lag_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out2 = load.ts().lag(-1);
  auto out3 = load.ts().lead(1);
  std::cout << out2; std::cout << "\n";
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  15
2  30
3  NULL
ptype: Series

0  20
1  15
2  30
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A pre-existing missing entry in the source shelf stays `NULL` after shifting, even though its underlying storage is a real number.

<!-- example: table/reference/shelf_ts/lag_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out4 = with_gap.ts().lag(1);
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  10
2  NULL
3  30
ptype: Series
```
<!-- /example -->

### Example 4

A non-numeric shelf throws.

<!-- example: table/reference/shelf_ts/lag_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.ts().lag(1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::lag: source must be Series
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/lag_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().lag(1);
  } catch (const pluss::Error& e) {
    std::cout << "lag: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag: TimeSeriesAccessor::lag: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::lead`](lead.md): the mirror-image shift.
- [`TimeSeriesAccessor::lag_block`](lag_block.md): computing several lags of the
  same shelf at once, each as its own `DataFrame` column.
- [`Shelf::shift`](../shelf/shift.md): the equivalent top-level operation outside the
  `ts()` accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="lag_block.html">
    <span class="label">Next</span>
    <span class="title">lag_block</span>
  </a>
</div>

