<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4095576ad90b -->

# DataFrameLabelAccessor::has

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
bool DataFrameLabelAccessor::has() const
Shelf DataFrameLabelAccessor::has(double value) const
Shelf DataFrameLabelAccessor::has(std::string_view value) const
Shelf DataFrameLabelAccessor::has(const char* value) const
Shelf DataFrameLabelAccessor::has(const Shelf& values) const
```

## What It Does

Two unrelated questions share this name:

- **`has()`** (no arguments) answers a structural question: does this frame
  have **structured** (named, multi-level-capable) case labels at all — i.e.,
  were they built via a route like [`set(feature_name)`](set.md) rather than
  left as the default integer index or a raw axis from
  [`set(const Shelf&)`](set.md)?
- **`has(value)`** / **`has(values)`** answer an elementwise membership
  question: for each row, does its case label equal `value` (single-value
  overloads), or match *any* of `values` (the `Shelf` overload, an "is one
  of" test)?

- The no-argument overload is purely structural — it says nothing about
  whether any particular value is present.
- `has(values)` is an elementwise "is one of" test across the whole `values`
  collection, not a single membership question about the frame as a whole.

## Parameters

**value** (`double` / `std::string_view` / `const char*`)

A single value to test each case label against, elementwise.

**values** (`const Shelf&`)

A collection of values; each row is `true` if its case label matches *any* of
them.

## Returns

`bool`
    (No-argument overload) Whether the frame's case labels are structured.

`Shelf`
    (Value-taking overloads) A boolean shelf, one entry per row, displayed
    against the case labels, `display_name` `"has"`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check structure before and after promoting a feature to case labels.

<!-- example: table/reference/dataframe_label/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});

  std::cout << orders.labels().has();

  auto labeled = orders.labels().set("region");
  std::cout << labeled.labels().has();
  return 0;
}
```

Output

```text
01
```
<!-- /example -->

### Example 2

Elementwise membership against a single value, and against several.

<!-- example: table/reference/dataframe_label/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");
  auto eq_east = labeled.labels().has("east");
  std::cout << eq_east; std::cout << "\n";

  auto in_set = labeled.labels().has(Shelf(pluss::make_note({"west", "north"})));
  std::cout << in_set; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  true
 west  false
 east  true
north  false
Name: has, ptype: Series

 east  false
 west  true
 east  false
north  true
Name: has, ptype: Series
```
<!-- /example -->

### Example 3

Elementwise membership on a numeric (`Series`) case-label axis, using the `double` overload.

<!-- example: table/reference/dataframe_label/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}},
      Shelf(pluss::make_series({10.0, 20.0, 10.0, 30.0})));
  std::cout << readings; std::cout << "\n";

  auto eq_ten = readings.labels().has(10.0);
  std::cout << eq_ten; std::cout << "\n";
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
10  true
20  false
10  true
30  false
Name: has, ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_label/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  DataFrame bad;
  try {
    std::cout << bad.labels().has();
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::set`](set.md): the operation that turns `has()`
  from `false` to `true`.
- [`DataFrameLabelAccessor::pos`](pos.md),
  [`DataFrameLabelAccessor::find`](find.md): locate *where* a value occurs,
  rather than just whether it does.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="intersect.html">
    <span class="label">Next</span>
    <span class="title">intersect</span>
  </a>
</div>

