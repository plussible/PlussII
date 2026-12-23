<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3f5b60b3e713 -->

# DataFrameLabelAccessor::fillnull

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::fillnull(double value) const
Shelf DataFrameLabelAccessor::fillnull(std::string_view value) const
Shelf DataFrameLabelAccessor::fillnull(const char* value) const
Shelf DataFrameLabelAccessor::fillnull(const pluss::Timeline& value) const
```

## What It Does

Replaces every null case label with `value` and returns the filled case-label
**values** — it does **not** apply the fill back to the frame automatically.
To actually change the frame's case labels, pass the result to
[`set()`](set.md).

Pick the overload matching the case labels' own kind: `double` for a numeric
(`Series`) axis, `std::string_view`/`const char*` for `Note`, `Timeline` for a
`Timeline` axis.

- Returns values only; chain into [`set()`](set.md) to actually update the
  frame's case labels.
- Choose the overload matching the case labels' `ShelfKind` — passing a
  `double` to a `Note` axis (or vice versa) doesn't fit any overload and won't
  compile.
- The `std::string_view`/`const char*` overloads work the same way as
  Example 1's `double` overload, just for a `Note`-kind axis instead of a
  numeric one — pass the replacement text directly, e.g.
  `readings.labels().fillnull("unknown")`.

## Parameters

**value**

The replacement for every null case label, typed to match the case labels'
own kind.

## Returns

`Shelf`
    The case-label values with nulls replaced — not yet applied back to the
    frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Fill a null in a numeric case-label axis.

<!-- example: table/reference/dataframe_label/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));
  std::cout << readings; std::cout << "\n";

  auto filled = readings.labels().fillnull(0.0);
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | value
------------
10   | 1    
NULL | 2    
30   | 3    
------------
[3 cs x 1 feat]
0  10
1  0
2  30
ptype: Series
```
<!-- /example -->

### Example 2

Fill a `NaT` in a `Timeline` case-label axis, using the `pluss::Timeline` overload.

<!-- example: table/reference/dataframe_label/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "", "2024-01-03T00:00:00Z"})));
  std::cout << readings; std::cout << "\n";

  auto filled = readings.labels().fillnull(pluss::make_timeline("2024-01-02T00:00:00Z"));
  std::cout << filled; std::cout << "\n";
  return 0;
}
```

Output

```text
==============================
                       | value
------------------------------
2024-01-01 00:00:00.0~ | 1    
NaT                    | 2    
2024-01-03 00:00:00.0~ | 3    
------------------------------
[3 cs x 1 feat]
0  2024-01-01 00:00:00.0~
1  NaT
2  2024-01-03 00:00:00.0~
ptype: Timeline
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"value", Shelf(pluss::make_series({1.0, 2.0, 3.0}))}},
      Shelf(pluss::make_series({10.0, 0.0, 30.0}), pluss::make_series(std::vector<bool>{true, false, true})));
  DataFrame bad;
  try {
    auto filled = bad.labels().fillnull(0.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::isnull`](isnull.md),
  [`DataFrameLabelAccessor::notnull`](notnull.md): check which case labels are
  null before (or instead of) filling them.
- [`DataFrameLabelAccessor::set`](set.md): apply the filled values back to the
  frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="find.html">
    <span class="label">Next</span>
    <span class="title">find</span>
  </a>
</div>

