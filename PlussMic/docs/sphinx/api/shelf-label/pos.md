<!-- pluss-hand-authored -->

# ShelfLabelAccessor::pos

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::pos(double value) const
Shelf ShelfLabelAccessor::pos(std::string_view value) const
```

## What It Does

Returns **every** position where the bound shelf's case label equals
`value`. Throws if `value` never occurs. Unlike [`find()`](find.md), which
returns only the first match for each of several targets, `pos()` returns
*all* matches for a single target.

The `double` overload converts `value` to its display-string form and
dispatches to the `std::string_view` overload internally — both end up
comparing against the case labels' own string representation.

- Throws if `value` doesn't occur at all.
- Returns *every* match, unlike [`find()`](find.md)'s first-match-only
  lookup.

## Parameters

**value** (`double` / `std::string_view`)

The value to locate every occurrence of.

## Returns

`Shelf`
    `Int64` positions where the case label equals `value`, one entry per
    match, `display_name` `"pos"`, plain default integer index.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Locate every occurrence of a repeated case-label value.

<!-- example: table/reference/shelf_label/pos_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().pos("east");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  2
Name: pos, ptype: Series
```
<!-- /example -->

### Example 2

Locate a value on a numeric case-label axis, using the `double` overload.

<!-- example: table/reference/shelf_label/pos_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                       .label().set(Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));

  auto out2 = readings.label().pos(10.0);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  2
Name: pos, ptype: Series
```
<!-- /example -->

### Example 3

Look up a value that doesn't occur, to see the call throw.

<!-- example: table/reference/shelf_label/pos_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  try {
    auto bad = tagged.label().pos("south");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::label().pos: label not found
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/pos_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().pos("east");
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pos: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::find`](find.md): first-match lookup for several
  target values at once, instead of every match for one value.
- [`ShelfLabelAccessor::has`](has.md): a membership check that never
  throws, as a safe precondition.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="range.html">
    <span class="label">Next</span>
    <span class="title">range</span>
  </a>
</div>

