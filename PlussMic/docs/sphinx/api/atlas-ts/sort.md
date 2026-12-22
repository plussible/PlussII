<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa227b7d86b8 -->

# AtlasTsAccessor::sort

[Back to AtlasTsAccessor API Reference](../../atlas_ts_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasTsAccessor::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Orders the cases of every frame by their time, oldest first by default.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (default) orders oldest first. |
| `nulls_last` | True (default) puts missing times last. |

## Returns

An `Atlas` of the same shape with the cases in time order.

## Errors

Raises `pluss::Error` when a frame has no numeric feature (a feature that is not numeric is left out of the result), and when the atlas was declared without a value.

## Practical Examples

### Example 1

Sort cases that arrived out of order.

<!-- example: table/reference/atlas_ts/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({3.0, 1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  std::cout << data.ts().sort().frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1    
2024-01-02 | 2    
2024-01-03 | 3    
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Newest first.

<!-- example: table/reference/atlas_ts/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({3.0, 1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  std::cout << data.ts().sort(false).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-03 | 3    
2024-01-02 | 2    
2024-01-01 | 1    
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Both arguments written out: oldest first, missing times last.

<!-- example: table/reference/atlas_ts/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({3.0, 1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-03T00:00:00Z", "2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  std::cout << data.ts().sort(true, true).frame(0) << "\n";
  return 0;
}
```

Output

```text
==================
           | price
------------------
2024-01-01 | 1    
2024-01-02 | 2    
2024-01-03 | 3    
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: cases with no time labels cannot be ordered.

<!-- example: table/reference/atlas_ts/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({100.0, 110.0, 99.0, 120.0}))}}),
      DataFrame({{"price", Shelf(pluss::make_series({50.0, 55.0, 60.0, 54.0}))}}),
  });
  try {
    std::cout << data.ts().sort().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Atlas::ts().sort: cases must be Timeline. Set the case labels of each frame to a timeline first, with frame.label().set("date")
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_ts/sort_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.ts().sort().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Atlas::ts: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`returns`](returns.md): a neighbour
- [`log_returns`](log_returns.md): a neighbour
- [`diff`](diff.md): a neighbour
- [`lag`](lag.md): a neighbour
- [`lead`](lead.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rolling.html">
    <span class="label">Previous</span>
    <span class="title">rolling</span>
  </a>
</div>
