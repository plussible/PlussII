<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ad6405435146 -->

# DataFrameTsAccessor::sort

[Back to DataFrameTsAccessor API Reference](../../dataframe_ts_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameTsAccessor::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Reorders every bound feature's rows into chronological order along the accessor's
time axis. That axis is either an explicit `TsOptions.axis` (if supplied when
`.ts()` was called), or — when no explicit axis is set — the frame's own case
labels, which must already be `Timeline`/`TimeIndex` kind (this method throws
otherwise). The result carries the same time axis, now sorted, as its case labels.

- With no explicit `TsOptions.axis`, this method requires the frame's own case
  labels to already be `Timeline`/`TimeIndex` — it throws if they're a plain
  numeric or `Note` index instead.
- This is distinct from [`DataFrame::labels().sort()`](../dataframe/labels.md),
  which sorts by whatever kind the case labels happen to be; `ts().sort()` is
  specifically the time-axis-aware entry point within the `ts()` accessor.

## Parameters

**ascending** (`bool`, default `true`)

Sort chronologically forward (`true`) or backward (`false`).

**nulls_last** (`bool`, default `true`)

Whether undefined axis positions sort after (`true`) or before (`false`) every
defined position.

## Returns

`DataFrame`
    A new frame containing the accessor's bound features, reordered into
    chronological order along the time axis, with that axis as its case labels.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort a frame whose case labels are an out-of-order `Timeline`.

<!-- example: table/reference/dataframe_ts/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-03T00:00:00Z",
          "2024-01-01T00:00:00Z",
          "2024-01-02T00:00:00Z",
      })));
  std::cout << readings; std::cout << "\n";
  auto out = readings.ts().sort();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | value
------------------
2024-01-03 | 30   
2024-01-01 | 10   
2024-01-02 | 20   
------------------
[3 cs x 1 feat]
==================
           | value
------------------
2024-01-01 | 10   
2024-01-02 | 20   
2024-01-03 | 30   
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Pass `ascending = false` to sort the same frame in reverse chronological order.

<!-- example: table/reference/dataframe_ts/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-03T00:00:00Z",
          "2024-01-01T00:00:00Z",
          "2024-01-02T00:00:00Z",
      })));
  auto descending = readings.ts().sort(false);
  std::cout << descending; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
           | value
------------------
2024-01-03 | 30   
2024-01-02 | 20   
2024-01-01 | 10   
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Pass `nulls_last = false` to change where an undefined (`NaT`) axis position sorts.

<!-- example: table/reference/dataframe_ts/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_nat = DataFrame(
      {{"value", Shelf(pluss::make_series({99.0, 20.0, 10.0}))}},
      Shelf(pluss::make_timeline({
          "",
          "2024-01-02T00:00:00Z",
          "2024-01-01T00:00:00Z",
      })));
  std::cout << with_nat; std::cout << "\n";

  auto nat_last = with_nat.ts().sort();
  std::cout << nat_last; std::cout << "\n";

  auto nat_first = with_nat.ts().sort(true, false);
  std::cout << nat_first; std::cout << "\n";
  return 0;
}
```

Output

```text
==============================
                       | value
------------------------------
NaT                    | 99   
2024-01-02 00:00:00.0~ | 20   
2024-01-01 00:00:00.0~ | 10   
------------------------------
[3 cs x 1 feat]
==============================
                       | value
------------------------------
NaT                    | 99   
2024-01-01 00:00:00.0~ | 10   
2024-01-02 00:00:00.0~ | 20   
------------------------------
[3 cs x 1 feat]
==============================
                       | value
------------------------------
NaT                    | 99   
2024-01-01 00:00:00.0~ | 10   
2024-01-02 00:00:00.0~ | 20   
------------------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

Call `sort()` on a frame whose case labels are a plain numeric index, with no explicit `TsOptions.axis`, to see it throw.

<!-- example: table/reference/dataframe_ts/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto untimed = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}});

  try {
    auto out = untimed.ts().sort();
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrameTsAccessor::sort: cases must be Timeline. Use df.labels().set("date") first
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_ts/sort_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({30.0, 10.0, 20.0}))}},
      Shelf(pluss::make_timeline({
          "2024-01-03T00:00:00Z",
          "2024-01-01T00:00:00Z",
          "2024-01-02T00:00:00Z",
      })));
  DataFrame bad;
  try {
    auto out = bad.ts().sort();
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameTsAccessor::rolling`](rolling.md) (calendar-duration overload),
  [`DataFrameTsAccessor::resample`](resample.md): other methods that rely on the
  same time-axis requirement this method sorts by.
- [`DataFrame::labels`](../dataframe/labels.md): the general case-label accessor,
  including its own `sort()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rolling_block.html">
    <span class="label">Previous</span>
    <span class="title">rolling_block</span>
  </a>
  <a class="next-link" href="sub.html">
    <span class="label">Next</span>
    <span class="title">sub</span>
  </a>
</div>

