<!-- pluss-hand-authored -->

# ShelfLabelAccessor::find

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::find(const Shelf& targets) const
```

## What It Does

For each value in `targets`, looks up the position of its **first**
occurrence among the bound shelf's case labels — `-1` if that value never
appears. Unlike [`pos()`](pos.md), which returns every match for a single
value, `find()` returns exactly one position (or `-1`) per target, for
potentially many targets at once.

- Only the **first** matching position is ever returned per target, even if
  the case labels have more than one match.
- The result is displayed against `targets`, not against this accessor's own
  case labels — so a target with no match still gets a row, labeled by that
  target value, holding `-1`.

## Parameters

**targets** (`const Shelf&`)

The values to look up, in the order positions should come back.

## Returns

`Shelf`
    One `Int64` position per target (`-1` if not found), `display_name`
    `"find"`, displayed against `targets` themselves.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Look up three target values, one of which isn't present.

<!-- example: table/reference/shelf_label/find_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto targets = Shelf(pluss::make_note({"west", "north", "south"}));
  auto out = tagged.label().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 west  1
north  3
south  -1
Name: find, ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/find_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto targets = Shelf(pluss::make_note({"west", "north", "south"}));
  Shelf bad;
  try {
    auto out = bad.label().find(targets);
  } catch (const pluss::Error& e) {
    std::cout << "find: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
find: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/find_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));

  auto targets = Shelf(pluss::make_note({"south", "north", "west"}));
  auto out = tagged.label().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
south  -1
north  0
 west  2
Name: find, ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::pos`](pos.md): all matching positions for a single
  value, rather than the first match for each of several targets.
- [`ShelfLabelAccessor::slice`](slice.md): a label-value-bounded range
  instead of individual lookups.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>

