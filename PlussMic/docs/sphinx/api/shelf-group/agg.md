<!-- pluss-hand-authored -->

# ShelfGrouped::agg

[Back to ShelfGrouped API Reference](../../shelf_group_accessor_api_reference)

## Signature

```cpp
DataFrame ShelfGrouped::agg(std::initializer_list<ShelfGroupSpec> specs) const
DataFrame ShelfGrouped::agg(pluss::RangeView<ShelfGroupSpec> specs) const
```

## What It Does

Computes one or more aggregates for every group in a single pass and returns them as a frame with one row per group.
Each `ShelfGroupSpec` names an output column and chooses the aggregate.

| `ShelfGroupSpec` field | Type | Meaning |
|---|---|---|
| `output` | `std::string` | The name of the result column. |
| `op` | `GroupOp` | One of `Count`, `Ndistinct`, `Sum`, `Mean`, `Median`, `Min`, `Max`, `Std`, `Var`, `Mode`. |

The behavior of each aggregate on `NULL` values, small groups and ties is described on its own page:
[`count`](count.md), [`ndistinct`](ndistinct.md), [`sum`](sum.md), [`mean`](mean.md), [`median`](median.md),
[`min`](min.md), [`max`](max.md), [`std`](std.md), [`var`](var.md), [`mode`](mode.md).

- `agg` collapses each group to one row. Use [`transform`](transform.md) to keep one row per input row.
- The single-aggregate methods such as [`sum`](sum.md) are shorthand for a one-spec `agg`.

## Parameters

**specs** (`std::initializer_list<ShelfGroupSpec>` or `pluss::RangeView<ShelfGroupSpec>`)

The aggregates to compute, in output order.

## Returns

`DataFrame`
    The key columns (`key`, `key_2`, ...) followed by one column per spec, named by `output`. Groups appear in
    first-occurrence order, or key order when the grouping was made with `ShelfGroupOptions::sort = true`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two aggregates in one pass.

<!-- example: table/reference/shelf_group/agg_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));

  std::cout << sales.group().by(region).agg({ShelfGroupSpec{"total", GroupOp::Sum}, ShelfGroupSpec{"avg", GroupOp::Mean}});
  return 0;
}
```

Output

```text
========================
     | key   total  avg 
------------------------
0    | east  90     30  
1    | west  60     30  
------------------------
[2 cs x 3 feat]
```
<!-- /example -->

### Example 2

One aggregate, named.

<!-- example: table/reference/shelf_group/agg_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));

  std::cout << sales.group().by(region).agg({ShelfGroupSpec{"biggest", GroupOp::Max}});
  return 0;
}
```

Output

```text
====================
     | key   biggest
--------------------
0    | east  50     
1    | west  40     
--------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

Numeric aggregates need a numeric value shelf.

<!-- example: table/reference/shelf_group/agg_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto words = Shelf(pluss::make_note({"p", "q", "r"}));
  auto key = Shelf(pluss::make_note({"a", "a", "b"}));

  try {
    auto out = words.group().by(key).agg({ShelfGroupSpec{"total", GroupOp::Sum}});
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: numeric aggregation requires a numeric Series shelf
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_group/agg_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  Shelf bad;
  try {
    std::cout << bad.group().by(region).agg({ShelfGroupSpec{"total", GroupOp::Sum}, ShelfGroupSpec{"avg", GroupOp::Mean}});
  } catch (const pluss::Error& e) {
    std::cout << "agg: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
agg: Shelf::group: source shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfGroupBuilder::by`](by.md): forms the groups.
- [`ShelfGrouped::transform`](transform.md): the same aggregates broadcast back to every row.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="by.html">
    <span class="label">Next</span>
    <span class="title">by</span>
  </a>
</div>

