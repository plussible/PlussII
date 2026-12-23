<!-- pluss-hand-authored -->

# ShelfLabelAccessor::map

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::map(const std::function<ShelfValue(const ShelfValue&)>& fn) const
```

## What It Does

Applies `fn` to every case label individually and reattaches the results as
the bound shelf's new case labels — a direct forward to
`Shelf::caselbl(Shelf::caselbl().map(fn))`. The shelf's own values are
untouched; only the case-label companion sequence changes.

```{note} Always reachable — unlike DataFrameLabelAccessor::map
`DataFrameLabelAccessor::map` throws on a structured (multi-level) frame,
since there's no single flat shelf to map over. A `Shelf`'s case labels
are always a single flat sequence, so `ShelfLabelAccessor::map` never has
that concern.
```

- `fn` must return a `ShelfValue` of a kind consistent with the rest of the
  output (a length-1 `Shelf` wrapped in `ShelfValue`, as constructed above).
- Only the case labels change — the bound shelf's own values are untouched.

## Parameters

**fn** (`const std::function<ShelfValue(const ShelfValue&)>&`)

A callback receiving one case label at a time (wrapped in a `ShelfValue`)
and returning its replacement.

## Returns

`Shelf`
    A new shelf, holding the same values as `*this`, with case labels
    replaced by `fn`'s output.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Append a suffix to every case label.

<!-- example: table/reference/shelf_label/map_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));
  std::cout << tagged; std::cout << "\n";

  auto out = tagged.label().map([](const ShelfValue& v) {
    return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
r1  100
r2  200
r3  150
r4  90
ptype: Series

r1!  100
r2!  200
r3!  150
r4!  90
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/map_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;


    auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                      .label().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));
    std::cout << tagged; std::cout << "\n";
  Shelf bad;
  try {
      auto out = bad.label().map([](const ShelfValue& v) {
        return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"})));
      });
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
r1  100
r2  200
r3  150
r4  90
ptype: Series

map: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"r4", "r3", "r2", "r1"})));
  std::cout << tagged; std::cout << "\n";

  auto out = tagged.label().map([](const ShelfValue& v) {
    return ShelfValue(Shelf(pluss::make_note(std::vector<std::string>{v.to_str() + "!"})));
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
r4  90
r3  150
r2  200
r1  100
ptype: Series

r4!  90
r3!  150
r2!  200
r1!  100
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::values`](values.md): pull the raw label shelf if a
  transform outside `map(...)` is needed.
- [`ShelfLabelAccessor::set`](set.md): the underlying mechanism this method
  applies its result through.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isnull.html">
    <span class="label">Previous</span>
    <span class="title">isnull</span>
  </a>
  <a class="next-link" href="monotonic.html">
    <span class="label">Next</span>
    <span class="title">monotonic</span>
  </a>
</div>

