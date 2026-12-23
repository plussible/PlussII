<!-- pluss-hand-authored -->

# TimeSeriesAccessor::returns

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::returns(std::int64_t periods = 1) const
```

## What It Does

Computes the fractional period-over-period change of the bound shelf:
`out[i] = x[i] / base[i] - 1`, where `base` is `x` shifted by `periods` (a lag when
`periods > 0`, a lead when `periods < 0`). A position is `NULL` wherever `x[i]` or
`base[i]` is missing, `base[i]` is `0`, or either value is non-finite. Restricted
to a numeric `Series` shelf; anything else throws.

- A `base` value of exactly `0` always produces `NULL`, regardless of `x[i]`,
  since the fractional change would otherwise be undefined or infinite.
- A pre-existing missing entry in the source shelf is honored — it produces
  `NULL` in every return that would otherwise reference it. See Example 4.
- `periods` must not be `0`, or it throws
  `"subsp::stats::ts::returns: periods cannot be zero"`.
- Restricted to numeric `Series` payloads; a `Note`/`Timeline`/`TimeIndex` shelf
  throws `"TimeSeriesAccessor::returns: source must be Series"`; a non-numeric
  `Series` throws `"TimeSeriesAccessor::returns: source Series must be numeric"`.

## Parameters

**periods** (`std::int64_t`, default `1`)

The shift distance used to build the comparison base. Positive shifts compare
each position against an earlier one (a lag); negative shifts compare against
a later one (a lead). Must not be `0`, or the call throws.

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the period-over-period
    fractional return.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the one-period return of a numeric shelf.

<!-- example: table/reference/shelf_ts/returns_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().returns(1);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  1
2  -0.25
3  1
ptype: Series
```
<!-- /example -->

### Example 2

Pass a negative `periods`, comparing each position against a *later* one (a lead) instead of an earlier one.

<!-- example: table/reference/shelf_ts/returns_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out_lead = load.ts().returns(-1);
  std::cout << out_lead; std::cout << "\n";
  return 0;
}
```

Output

```text
0  -0.5
1  0.3333333333
2  -0.5
3  NULL
ptype: Series
```
<!-- /example -->

### Example 3

A `base` of exactly `0` comes back `NULL` rather than infinity.

<!-- example: table/reference/shelf_ts/returns_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto delta = Shelf(pluss::make_series({10.0, 0.0, 20.0}));
  auto out2 = delta.ts().returns(1);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  -1
2  NULL
ptype: Series
```
<!-- /example -->

### Example 4

A pre-existing missing entry in the source shelf propagates into every return that touches it.

<!-- example: table/reference/shelf_ts/returns_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = with_gap.ts().returns(1);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  NULL
3  0.3333333333
ptype: Series
```
<!-- /example -->

### Example 5

Pass `periods = 0`, to see the call throw.

<!-- example: table/reference/shelf_ts/returns_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  try {
    auto out4 = load.ts().returns(0);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
subsp::stats::ts::returns: periods cannot be zero
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/returns_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().returns(1);
  } catch (const pluss::Error& e) {
    std::cout << "returns: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
returns: TimeSeriesAccessor::returns: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::log_returns`](log_returns.md): the logarithmic
  counterpart, additionally requiring both compared values to be strictly
  positive.
- [`TimeSeriesAccessor::diff`](diff.md): the absolute (non-fractional)
  period-over-period change.
- [`TimeSeriesAccessor::lag`](lag.md), [`TimeSeriesAccessor::lead`](lead.md): the
  underlying shift this method's comparison base is built from.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="resample.html">
    <span class="label">Previous</span>
    <span class="title">resample</span>
  </a>
  <a class="next-link" href="rolling.html">
    <span class="label">Next</span>
    <span class="title">rolling</span>
  </a>
</div>

