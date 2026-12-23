<!-- pluss-hand-authored -->

# TimeSeriesAccessor::lag_block

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
DataFrame TimeSeriesAccessor::lag_block(pluss::RangeView<std::int64_t> lags) const
```

## What It Does

Computes several [`lag()`](lag.md) shifts of the bound shelf at once, each as
its own output column named `"lag" + <lag value>`. Requires at least one lag.

- Each requested lag becomes its own output column, letting you compare several
  lag depths of the same shelf side by side in one call, rather than calling
  [`lag()`](lag.md) repeatedly and combining the results yourself.
- Output columns are always named `"lag" + <value>` — there's no way to
  customize the column names from this method directly.
- A pre-existing missing entry in the source shelf is honored in every lag
  column, the same as [`lag()`](lag.md) itself.

## Parameters

**lags** (`pluss::RangeView<std::int64_t>`)

The lag distances to compute, in the order given. Must not be empty, or it
throws.

## Returns

`DataFrame`
    A new frame with one column per requested lag (named `"lag1"`, `"lag2"`, and
    so on), same case labels as the bound shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute two lags of the same shelf at once.

<!-- example: table/reference/shelf_ts/lag_block_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  auto out = load.ts().lag_block({1, 2});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | lag1  lag2
-----------------
0    | NULL  NULL
1    | 10    NULL
2    | 20    10  
3    | 15    20  
-----------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

An empty `lags` throws.

<!-- example: table/reference/shelf_ts/lag_block_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  try {
    auto bad = load.ts().lag_block({});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::lag_block: expected at least one lag
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/lag_block_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto load = Shelf(pluss::make_series({10.0, 20.0, 15.0, 30.0}));
  Shelf bad;
  try {
    auto out = bad.ts().lag_block({1, 2});
  } catch (const pluss::Error& e) {
    std::cout << "lag_block: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lag_block: TimeSeriesAccessor::lag_block: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::lag`](lag.md): the single-lag building block this
  method computes several of at once.
- [`TimeSeriesAccessor::rolling_block`](rolling_block.md): the equivalent
  "several at once" pattern for rolling window statistics instead of lags.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lag.html">
    <span class="label">Previous</span>
    <span class="title">lag</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>

