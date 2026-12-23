<!-- pluss-hand-authored -->

# ShelfGroupBuilder::by

[Back to ShelfGroupBuilder API Reference](../../shelf_group_accessor_api_reference)

## Signature

```cpp
ShelfGrouped ShelfGroupBuilder::by(const Shelf& key) const
ShelfGrouped ShelfGroupBuilder::by(std::initializer_list<Shelf> keys) const
ShelfGrouped ShelfGroupBuilder::by(pluss::RangeView<Shelf> keys) const
```

## What It Does

Forms the groups. `Shelf::group()` only binds the value shelf and its `ShelfGroupOptions`; `by` supplies the key shelf
or shelves and returns a [`ShelfGrouped`](../shelf/group.md) on which the aggregate methods run. Rows with equal keys
belong to the same group. With several keys, a group is a distinct combination of key values.

- The key columns of a result are named `key` for the first key, then `key_2`, `key_3` and so on.
- A `ShelfGrouped` can be used for several aggregates. Grouping work is done once and reused.

## Parameters

**key** (`const Shelf&`, first overload)

One key shelf as long as the value shelf.

**keys** (`std::initializer_list<Shelf>` or `pluss::RangeView<Shelf>`)

Several key shelves, each as long as the value shelf.

Options come from `ShelfGroupOptions`:

| Field | Type | Default | Effect |
|---|---|---|---|
| `dropnull` | `bool` | `true` | Rows whose key is `NULL` are left out. When `false`, they form a group of their own. |
| `sort` | `bool` | `false` | Groups come back in key order instead of first-occurrence order. |

## Returns

`ShelfGrouped`
    The grouped handle. It performs no aggregation until one of its methods is called.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One key shelf.

<!-- example: table/reference/shelf_group/by_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));

  auto grouped = sales.group().by(region);
  std::cout << grouped.count();
  std::cout << grouped.sum();
  return 0;
}
```

Output

```text
==================
     | key   count
------------------
0    | east  3    
1    | west  2    
------------------
[2 cs x 2 feat]=================
     | key   sum 
-----------------
0    | east  90  
1    | west  60  
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Several keys in an initializer list make a composite key.

<!-- example: table/reference/shelf_group/by_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto tier = Shelf(pluss::make_note({"a", "a", "b", "b", "a"}));

  std::cout << sales.group().by({region, tier}).sum();
  return 0;
}
```

Output

```text
========================
     | key   key_2  sum 
------------------------
0    | east  a      60  
1    | west  a      20  
2    | east  b      30  
3    | west  b      40  
------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 3

`NULL` keys are dropped by default.

<!-- example: table/reference/shelf_group/by_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto key = Shelf(pluss::make_note({"x", "y", "x", "y", "x"}), pluss::make_series({true, true, false, true, true}));

  std::cout << sales.group().by(key).count();
  return 0;
}
```

Output

```text
==================
     | key   count
------------------
0    | x     2    
1    | y     2    
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 4

Keys must be as long as the values.

<!-- example: table/reference/shelf_group/by_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto short_key = Shelf(pluss::make_note({"a", "b"}));

  try {
    auto out = sales.group().by(short_key).count();
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ShelfGrouped: key length mismatch
```
<!-- /example -->

### Example 5

Keep a `NULL` key as its own group with `dropnull = false`.

<!-- example: table/reference/shelf_group/by_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto key = Shelf(pluss::make_note({"x", "y", "x", "y", "x"}), pluss::make_series({true, true, false, true, true}));

  ShelfGroupOptions options;
  options.dropnull = false;

  std::cout << sales.group(options).by(key).count();
  return 0;
}
```

Output

```text
==================
     | key   count
------------------
0    | x     2    
1    | y     2    
2    | NULL  1    
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_group/by_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  Shelf bad;
  try {
    auto grouped = bad.group().by(region);
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
by: Shelf::group: source shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::group`](../shelf/group.md): enters the grouped workflow.
- [`ShelfGrouped::agg`](agg.md), [`transform`](transform.md), [`filter`](filter.md): what to do with the groups.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="agg.html">
    <span class="label">Previous</span>
    <span class="title">agg</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>

