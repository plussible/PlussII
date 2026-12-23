<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8cb01b1c4b3c -->

# DataFrame::info

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
void DataFrame::info(const display::DisplayOptions& options = {})

void DataFrame::info(std::ostream& os, const display::DisplayOptions& options = {})
```

## What It Does

`info()` prints a concise, two-part health check of a frame: a short **summary block**
(shape, case range, null-row count, a per-ptype feature tally, and an estimated memory
footprint) followed by a **feature inventory** listing every column with its non-null
count and its logical payload type. It is the fastest way to answer the three questions you
almost always ask right after loading or deriving a frame: *how big is this, what shape
are the columns, and where is data missing?*

Unlike [`describe()`](describe.md), which summarizes the **values** of numeric features
(mean, spread, quantiles), `info()` summarizes the **structure** of the whole frame,
including non-numeric columns. Reach for `info()` first when you inspect a frame you did
not build yourself — after `load_csv`, `load_excel`, a `join`, or a grouped `agg()` result — and use
`describe()` once you already know the shape is what you expect and want to look at the
numbers themselves.

Both overloads compute the same content; the first prints to `stdout`, the second writes
to any `std::ostream` you provide (useful for capturing the report into a log file or a
string stream instead of the terminal).

`info()` never mutates the frame and never touches non-participating columns: every
feature that exists on the frame is listed exactly once in the inventory, in its current
column order, regardless of concrete scalar dtype.

- On a frame with many features, the inventory table truncates the middle rows with a
  single `...` row once the number of features exceeds the terminal's row budget,
  keeping a handful of rows from the top and bottom of the feature list visible. This
  mirrors the row-truncation behavior of the plain frame renderer used by
  [`show()`](show.md) / [`to_string()`](to_string.md); it is a display concern only and
  never changes what `dtypes()`, `nfeatures()`, or any other accessor reports.
- `Memory` is an estimate: numeric `Series` columns count `itemsize * cases`, `Note`
  columns sum the byte length of every string cell, and one extra byte per case is added
  for any column that carries a validity (null) mask. It is meant for a quick sense of
  scale, not for precise capacity planning.
- `Null Case Rows` counts rows where **at least one** feature is null, computed as
  `frame.isnull().any(Axis::Case).sum()`. It will not tell you *which* feature is null in
  a given row on its own — cross-reference the feature inventory's non-null counts, or
  call [`isnull()`](isnull.md) directly for a full missing-value mask.

## Parameters

**options** (`const display::DisplayOptions&`, default `{}`)

Rendering options shared with the rest of the display subsystem
(`DataFrame::show`, `to_string`, `describe`, `corr`, ...). The fields that matter most for
`info()` specifically:

- `terminal_width` / `terminal_height`: override the detected terminal size. Leave at
  `0` (the default) to auto-detect from the controlling terminal, or from `$COLUMNS` /
  `$LINES` when output is not a TTY (for example, when it is redirected to a file, as
  happens whenever these docs' examples were captured).
- `show_shape_footer`: unused by `info()` itself — the summary block already reports
  `Cases` and `Features` explicitly, so no separate `[N cs x M feat]` footer is appended.
- `mode` (`DisplayMode::Auto` / `Compact` / `Wide`): influences how many feature rows are
  shown before the inventory table truncates with `...` on very wide frames (see Notes).

You will rarely need to construct a non-default `DisplayOptions` just for `info()` — the
defaults auto-detect a sensible terminal width and print everything for typical frames.

**os** (`std::ostream&`)

Destination stream for the second overload. Pass `std::cout` explicitly, a
`std::ostringstream` to capture the report as a string (via `info_string()` is usually
more convenient for that use case, see Notes), or a file stream to append the report to
a log.

## Returns

`void`
    `info()` performs the side effect of printing and returns nothing. Use
    [`DataFrame::info_string()`](info_string.md) when you need the report as a
    `std::string` instead of writing it somewhere.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Inspect a frame with mixed dtypes and missing values right after building it.

<!-- example: table/reference/dataframe/info_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  orders.info();
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
========================================
Field          | Value                  
----------------------------------------
Class          | pluss::table::DataFrame
Cases          | 6                      
Features       | 6                      
Case Range     | 0 -> 5                 
Null Case Rows | 2                      
PTypes         | Note(2), Series(4)     
Memory         | 328.00 B               
----------------------------------------
=======================================
#  | Feature     Non-Null Cases  PType 
---------------------------------------
0  | order_id    6               Series
1  | city        6               Note  
2  | product     6               Note  
3  | units       6               Series
4  | unit_price  5               Series
5  | discount    5               Series
---------------------------------------
================================================================
     | order_id  city    product     units  unit_price  discount
----------------------------------------------------------------
0    | 101       Accra   Laptop      2      1200        0.1     
1    | 102       Accra   Headphones  5      45.5        0.05    
2    | 103       Tema    Laptop      1      1150        NULL    
3    | 104       Tema    Monitor     3      320         0.08    
4    | 105       Kumasi  Headphones  4      42          0.05    
5    | 106       Kumasi  Monitor     2      NULL        0.12    
----------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 2

Write the same report to a stream instead of the terminal.

<!-- example: table/reference/dataframe/info_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  std::ostringstream log;
  orders.info(log);
  // log.str() now holds the exact text shown above, ready to append to a run log
  // or attach to a test failure message.
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
================================================================
     | order_id  city    product     units  unit_price  discount
----------------------------------------------------------------
0    | 101       Accra   Laptop      2      1200        0.1     
1    | 102       Accra   Headphones  5      45.5        0.05    
2    | 103       Tema    Laptop      1      1150        NULL    
3    | 104       Tema    Monitor     3      320         0.08    
4    | 105       Kumasi  Headphones  4      42          0.05    
5    | 106       Kumasi  Monitor     2      NULL        0.12    
----------------------------------------------------------------
[6 cs x 6 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/info_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",       Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Kumasi", "Kumasi"}))},
      {"product",    Shelf(pluss::make_note({"Laptop", "Headphones", "Laptop", "Monitor", "Headphones", "Monitor"}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  DataFrame bad;
  try {
    bad.info();
  } catch (const pluss::Error& e) {
    std::cout << "info: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
info: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::info_string`](info_string.md): the same report returned as a `std::string`
  instead of printed.
- [`DataFrame::describe`](describe.md): value-level statistics for numeric features
  instead of structural metadata.
- [`DataFrame::dtypes`](dtypes.md): the concrete per-feature scalar dtype.
- [`DataFrame::isnull`](isnull.md): the full boolean missing-value mask behind `Null Case
  Rows`.
- [`DataFrame::shape`](shape.md): just the `(cases, features)` pair without the rest of
  the report.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="height.html">
    <span class="label">Previous</span>
    <span class="title">height</span>
  </a>
  <a class="next-link" href="info_string.html">
    <span class="label">Next</span>
    <span class="title">info_string</span>
  </a>
</div>

