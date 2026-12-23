<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: edc298cd39a8 -->

# Stream::group

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamGroupBuilder pluss::kindle::Stream::group(const pluss::table::ShelfGroupOptions& options = {}) const
```

## What It Does

Starts a grouped computation: call `by` with a column of keys, then ask for the statistic. Positions with equal keys form a group.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::table::ShelfGroupOptions`, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `dropnull` | `bool` | `true` | False makes missing keys a group of their own. |
| `sort` | `bool` | `false` | True orders the groups by key instead of first appearance. |

## Returns

A `StreamGroupBuilder`. Its `by` method takes the keys as a `Stream` or a `pluss::table::Shelf`; the statistics then return a `pluss::kindle::Catalog` with one row per group.

## Errors

Raises `pluss::Error` when the keys have another length, and when the stream was declared without a value.

## Practical Examples

### Example 1

Name the keys with `by`, then ask for a statistic of each group.

<!-- example: kindle/reference/stream/group_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east", "west"}));
  std::cout << sales.group().by(shop).sum().to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [key, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 2       | [east, west]                                     
sum                      | Series       | Series[float64]  | 2       | [7, 11]                                          
========================================================================================================================
```
<!-- /example -->

### Example 2

`agg` computes several statistics at once, and `transform` gives each position its group's value.

<!-- example: kindle/reference/stream/group_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east", "west"}));
  const auto table = sales.group().by(shop).agg({{"total", pluss::table::GroupOp::Sum}, {"biggest", pluss::table::GroupOp::Max}});
  std::cout << table.to_string() << "\n";
  std::cout << sales.group().by(shop).transform(pluss::table::GroupOp::Mean).to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [key, total, biggest]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 2       | [east, west]                                     
total                    | Series       | Series[float64]  | 2       | [7, 11]                                          
biggest                  | Series       | Series[float64]  | 2       | [5, 7]                                           
========================================================================================================================
0  3.5
1  5.5
2  3.5
3  5.5
ptype: Series
```
<!-- /example -->

### Example 3

`sort` orders the groups by key; without it they keep the order of first appearance.

<!-- example: kindle/reference/stream/group_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Stream(pluss::make_note({"west", "east", "west"}));
  std::cout << sales.group().by(shop).sum().to_string() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.sort = true;
  std::cout << sales.group(options).by(shop).sum().to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [key, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 2       | [west, east]                                     
sum                      | Series       | Series[float64]  | 2       | [7, 7]                                           
========================================================================================================================
========================================================================================================================
kindle::Catalog  keys=2
keys: [key, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 2       | [east, west]                                     
sum                      | Series       | Series[float64]  | 2       | [7, 7]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing key is left out by default; `dropnull = false` makes it a group.

<!-- example: kindle/reference/stream/group_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east"}), pluss::make_series({true, false, true}));
  std::cout << sales.group().by(shop).sum().to_string() << "\n";
  pluss::table::ShelfGroupOptions options;
  options.dropnull = false;
  std::cout << sales.group(options).by(shop).sum().to_string() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [key, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 1       | [east]                                           
sum                      | Series       | Series[float64]  | 1       | [7]                                              
========================================================================================================================
========================================================================================================================
kindle::Catalog  keys=2
keys: [key, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
key                      | Note         | Note             | 2       | [east, NULL]                                     
sum                      | Series       | Series[float64]  | 2       | [7, 7]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the keys need one entry for each value.

<!-- example: kindle/reference/stream/group_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto sales = Stream(pluss::make_series({5.0, 7.0, 2.0, 4.0}));
  const auto shop = Stream(pluss::make_note({"east", "west", "east", "west"}));
  const auto short_key = Stream(pluss::make_note({"east"}));
  try {
    std::cout << sales.group().by(short_key).sum().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: ShelfGrouped: key length mismatch
```
<!-- /example -->

## See Also

- [`freq`](freq.md): count each value
- [`reduce_groups`](reduce_groups.md): reduce records by a group number
- [`distinct`](distinct.md): each value once

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>
