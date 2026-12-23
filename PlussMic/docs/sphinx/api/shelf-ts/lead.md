<!-- pluss-hand-authored -->

# TimeSeriesAccessor::lead

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::lead(std::int64_t periods = 1) const
```

## What It Does

Shifts the bound shelf `periods` positions backward: `out[i] = x[i + periods]` where
that index is in bounds, `NULL` otherwise. A negative `periods` delegates to
[`lag()`](lag.md) with the sign flipped — `lead(-periods)` and `lag(periods)` are the
same operation. Restricted to a numeric `Series` shelf; anything else throws.

- `lead(periods)` with a negative `periods` is exactly `lag(-periods)` — the two
  methods share one implementation, differing only in shift direction.
- A pre-existing missing entry in the source shelf is honored, not just the
  `NULL`s the shift itself introduces — see Example 2.
- Restricted to numeric `Series` payloads; a `Note`/`Timeline`/`TimeIndex` shelf
  throws `"TimeSeriesAccessor::lead: source must be Series"`; a non-numeric `Series`
  throws `"TimeSeriesAccessor::lead: source Series must be numeric"`.

## Parameters

**periods** (`std::int64_t`, default `1`)

The number of positions to shift backward. Negative values behave as
[`lag(-periods)`](lag.md) instead.

## Returns

`Shelf`
    A new shelf, same length as the bound source, led by `periods` positions.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lead a numeric shelf by one position.

<!-- example: table/reference/shelf_ts/lead_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().lead(1);
  std::cout << out; std::cout << "\n";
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
```
<!-- /example -->

### Example 2

A pre-existing missing entry in the source shelf is honored, not just the `NULL`s the shift itself introduces.

<!-- example: table/reference/shelf_ts/lead_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out2 = with_gap.ts().lead(1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  30
2  40
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A non-numeric shelf throws.

<!-- example: table/reference/shelf_ts/lead_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = words.ts().lead(1);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::lead: source must be Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/lead_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().lead(1);
  } catch (const pluss::Error& e) {
    std::cout << "lead: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lead: TimeSeriesAccessor::lead: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::lag`](lag.md): the mirror-image shift.
- [`Shelf::shift`](../shelf/shift.md): the equivalent top-level operation (a negative
  `shift` argument corresponds to a lead) outside the `ts()` accessor.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="le.html">
    <span class="label">Previous</span>
    <span class="title">le</span>
  </a>
  <a class="next-link" href="log_returns.html">
    <span class="label">Next</span>
    <span class="title">log_returns</span>
  </a>
</div>

