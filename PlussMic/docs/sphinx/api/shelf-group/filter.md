<!-- pluss-hand-authored -->

# ShelfGrouped::filter

[Back to ShelfGrouped API Reference](../../shelf_group_accessor_api_reference)

## Signature

```cpp
Shelf ShelfGrouped::filter(const pluss::Series& keep) const
Shelf ShelfGrouped::filter(const Shelf& keep) const
```

## What It Does

Keeps or drops whole groups. `keep` has one boolean per group, in group order. The result is the value shelf with only
the rows of kept groups, in their original order.

- Compute the flags from an aggregate, for example the groups whose [`sum`](sum.md) exceeds a limit, and pass them in.

## Parameters

**keep** (`const pluss::Series&` or `const Shelf&`)

One flag per group, in the order the aggregate methods list the groups: first occurrence of the key, or key order with
`ShelfGroupOptions::sort = true`.

## Returns

`Shelf`
    The rows of the groups whose flag is true.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep the rows of the first group only.

<!-- example: table/reference/shelf_group/filter_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto keep = pluss::make_series({1.0, 0.0}).gt(0.5);   // one flag per group, in group order

  std::cout << sales.group().by(region).filter(keep);
  return 0;
}
```

Output

```text
0  10
1  30
2  50
ptype: Series
```
<!-- /example -->

### Example 2

Pass the flags as a `Shelf`.

<!-- example: table/reference/shelf_group/filter_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto keep = Shelf(pluss::make_series({0.0, 1.0}).gt(0.5));

  std::cout << sales.group().by(region).filter(keep);
  return 0;
}
```

Output

```text
0  20
1  40
ptype: Series
```
<!-- /example -->

### Example 3

One flag per group is required.

<!-- example: table/reference/shelf_group/filter_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto keep = pluss::make_series({1.0, 0.0, 1.0}).gt(0.5);

  try {
    auto out = sales.group().by(region).filter(keep);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ShelfGrouped::filter: keep mask length must equal number of groups
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_group/filter_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto region = Shelf(pluss::make_note({"east", "west", "east", "west", "east"}));
  auto keep = pluss::make_series({1.0, 0.0}).gt(0.5);
  Shelf bad;
  try {
       // one flag per group, in group order

    std::cout << bad.group().by(region).filter(keep);
  } catch (const pluss::Error& e) {
    std::cout << "filter: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
filter: Shelf::group: source shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`ShelfGroupBuilder::by`](by.md): forms the groups.
- [`ShelfGrouped::transform`](transform.md): per-row access to group aggregates.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count.html">
    <span class="label">Previous</span>
    <span class="title">count</span>
  </a>
  <a class="next-link" href="max.html">
    <span class="label">Next</span>
    <span class="title">max</span>
  </a>
</div>

