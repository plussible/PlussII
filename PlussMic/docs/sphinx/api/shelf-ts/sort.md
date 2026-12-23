<!-- pluss-hand-authored -->

# TimeSeriesAccessor::sort

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::sort(const Shelf& axis, bool ascending = true, bool nulls_last = true) const
```

## What It Does

Reorders the values of the bound shelf by a time axis. `axis` must have exactly one instant per value. The
result is labelled by the sorted axis, so every value keeps its own instant.

## Parameters

**axis** (`const Shelf&`)

The `Timeline` shelf that gives the order. Its length must equal the length of the bound shelf.

**ascending** (`bool`, default `true`)

`true` orders from the earliest instant, `false` from the latest.

**nulls_last** (`bool`, default `true`)

Where `NULL` instants go: at the end when `true`, at the start when `false`.

## Returns

`Shelf`
    A new shelf with the values in axis order, labelled by the sorted axis.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Put values recorded out of order into time order.

<!-- example: table/reference/shelf_ts/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto axis = Shelf(pluss::make_timeline({"2024-12-25T00:00:00Z", "2024-03-14T09:30:00Z", "2024-06-01T00:00:00Z"}));
  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));

  std::cout << values.ts().sort(axis);
  return 0;
}
```

Output

```text
2024-03-14 09:30:00  10
2024-06-01 00:00:00  20
2024-12-25 00:00:00  30
ptype: Series
```
<!-- /example -->

### Example 2

Newest first.

<!-- example: table/reference/shelf_ts/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto axis = Shelf(pluss::make_timeline({"2024-12-25T00:00:00Z", "2024-03-14T09:30:00Z", "2024-06-01T00:00:00Z"}));
  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));
  std::cout << values.ts().sort(axis, false);
  return 0;
}
```

Output

```text
2024-12-25 00:00:00  30
2024-06-01 00:00:00  20
2024-03-14 09:30:00  10
ptype: Series
```
<!-- /example -->

### Example 3

An axis of the wrong length is refused.

<!-- example: table/reference/shelf_ts/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));
  auto short_axis = Shelf(pluss::make_timeline({"2024-03-14T09:30:00Z", "2024-12-25T00:00:00Z"}));

  try {
    auto out = values.ts().sort(short_axis);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
TimeSeriesAccessor::sort: axis length must match values
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto axis = Shelf(pluss::make_timeline({"2024-12-25T00:00:00Z", "2024-03-14T09:30:00Z", "2024-06-01T00:00:00Z"}));
  auto values = Shelf(pluss::make_series({30.0, 10.0, 20.0}));
  Shelf bad;
  try {
    std::cout << bad.ts().sort(axis);
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: TimeSeriesAccessor::sort: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::ts`](../shelf/ts.md): enters the accessor.
- [`TimeSeriesAccessor::calendar`](calendar.md): break an axis into calendar components.


