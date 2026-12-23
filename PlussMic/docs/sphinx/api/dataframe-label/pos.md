<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3f59b5819232 -->

# DataFrameLabelAccessor::pos

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::pos(double value) const
Shelf DataFrameLabelAccessor::pos(std::string_view value) const
Shelf DataFrameLabelAccessor::pos(const char* value) const
```

## What It Does

Returns **every** position where the case label equals `value`. Throws if
`value` never occurs. Unlike [`find()`](find.md), which returns only the first
match for each of several targets, `pos()` returns *all* matches for a single
target.

- Throws if `value` doesn't occur at all — check
  [`has(value)`](has.md) first if absence is possible.
- Returns *every* match, unlike [`find()`](find.md)'s first-match-only lookup.

## Parameters

**value** (`double` / `std::string_view` / `const char*`)

The value to locate every occurrence of.

## Returns

`Shelf`
    `Int64` positions where the case label equals `value`, one entry per
    match, `display_name` `"pos"`, plain default integer index.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Locate every occurrence of a repeated case-label value.

<!-- example: table/reference/dataframe_label/pos_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().pos("east");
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

Locate a value on a numeric (`Series`) case-label axis, using the `double` overload.

<!-- example: table/reference/dataframe_label/pos_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));
  std::cout << readings; std::cout << "\n";

  auto out = readings.labels().pos(10.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
10   | 100  
20   | 200  
10   | 150  
30   | 90   
------------
[4 cs x 1 feat]
0  0
1  2
Name: pos, ptype: Series
```
<!-- /example -->

### Example 3

Look up a value that doesn't occur, to see the call throw.

<!-- example: table/reference/dataframe_label/pos_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  try {
    auto out = labeled.labels().pos("south");
  } catch (const std::exception& e) {
    std::cout << "threw\n";
  }
  return 0;
}
```

Output

```text
threw
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/pos_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));
  DataFrame bad;
  try {
    auto out = bad.labels().pos(10.0);
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pos: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::find`](find.md): first-match lookup for several
  target values at once, instead of every match for one value.
- [`DataFrameLabelAccessor::has`](has.md): a membership check that never
  throws, as a safe precondition.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="part.html">
    <span class="label">Previous</span>
    <span class="title">part</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>

