<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8367845ae0f8 -->

# DataFrame::unstack

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::unstack(const UnstackOptions& options) const
DataFrame DataFrame::unstack(std::string_view label) const  // shorthand for UnstackOptions{.label = label}
```

## What It Does

Pivots one named level out of a **multi-level case-label axis** so its distinct
values become new output columns — the (partial) inverse of
[`stack()`](stack.md)/[`pivot_table()`](pivot_table.md). `unstack()` requires the
frame to already have named case-label levels (built via
[`label().set({...}, true)`](labels.md)); the level named by `options.label` (or the
convenience overload's `label` argument) is the one that gets spread into columns,
while every *other* level stays as the row grouping key.

Whether the new column names get prefixed by the source feature name depends on how
many ordinary features remain on the frame at the time of the call: with exactly one
remaining feature, the pivoted columns are named directly after the level's distinct
values; with more than one, each gets prefixed as `feature + options.separator +
value` to keep them distinguishable.

- `unstack()` requires the frame to already have named case-label level(s) — build
  them first with [`label().set({...}, true)`](labels.md); it throws
  `"DataFrame::unstack: current DataFrame has no case labels"` otherwise.
- If a `(remaining-level combination, pivoted value)` pair occurs more than once in
  the source, `unstack()` throws `"duplicate cells found; aggregate before
  unstacking"` rather than silently picking one — aggregate with
  [`pivot_table()`](pivot_table.md) first if that's the actual intent.
- A remaining-level combination that never occurs for a given pivoted value produces
  a `NULL` cell there, the same convention [`pivot_table()`](pivot_table.md) uses.

## Parameters

**options** (`const UnstackOptions&`)

- **`label`** (`std::string`): the case-label level to pivot into columns. Must
  already exist on the frame's case-label axis.
- **`drop`** (`bool`, default `true`): whether the *remaining* case-label level(s)
  end up promoted back into the result's case-label axis (`true`) or kept as
  ordinary columns instead (`false`).
- **`sort`** (`bool`, default `true`): whether the pivoted column names are sorted
  alphabetically before being added.
- **`separator`** (`std::string`, default `"_"`): the separator between a source
  feature name and a pivoted value, used only when more than one feature remains
  (see above).

**label** (`std::string_view`, convenience overload)

Shorthand for `UnstackOptions{.label = label}` — every other option keeps its
default (`drop = true`, `sort = true`, `separator = "_"`).

## Returns

`DataFrame`
    A new frame with one row per distinct combination of the *remaining* case-label
    level(s), and one column per distinct value of the pivoted `label`.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Pivot one level out of a two-level case-label axis, with a single remaining feature (no column prefix).

<!-- example: table/reference/dataframe/unstack_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",    Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",   Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
  });
  std::cout << grades; std::cout << "\n";
  auto keyed = grades.labels().set({"student", "term"}, /*drop_features=*/true, "|");
  auto by_term = keyed.unstack("term");
  std::cout << by_term; std::cout << "\n";
  return 0;
}
```

Output

```text
============================
     | student  term   score
----------------------------
0    | Ada      mid    88   
1    | Ada      final  91   
2    | Kojo     mid    84   
3    | Kojo     final  89   
----------------------------
[4 cs x 3 feat]
==================
     | final  mid 
------------------
Ada  | 91     88  
Kojo | 89     84  
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

With more than one remaining feature, pivoted columns get prefixed by feature name.

<!-- example: table/reference/dataframe/unstack_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto grades_with_attendance = DataFrame({
      {"student",    Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",       Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",      Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
      {"attendance", Shelf(pluss::make_series({95.0, 90.0, 98.0, 92.0}))},
  });

  auto keyed_multi = grades_with_attendance.labels().set({"student", "term"}, true, "|");
  auto wide = keyed_multi.unstack("term");
  std::cout << wide; std::cout << "\n";
  return 0;
}
```

Output

```text
===============================================================
     | score_final  score_mid  attendance_final  attendance_mid
---------------------------------------------------------------
Ada  | 91           88         90                95            
Kojo | 89           84         92                98            
---------------------------------------------------------------
[2 cs x 4 feat]
```
<!-- /example -->

### Example 3

An error: an argument outside its allowed range.

<!-- example: table/reference/dataframe/unstack_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.unstack("nope");
    std::cout << "unstack: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::unstack: current DataFrame has no case labels
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/unstack_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto grades = DataFrame({
      {"student", Shelf(pluss::make_note({"Ada", "Ada", "Kojo", "Kojo"}))},
      {"term",    Shelf(pluss::make_note({"mid", "final", "mid", "final"}))},
      {"score",   Shelf(pluss::make_series({88.0, 91.0, 84.0, 89.0}))},
  });

  auto keyed = grades.labels().set({"student", "term"}, /*drop_features=*/true, "|");
  DataFrame bad;
  try {
    auto by_term = bad.unstack("term");
  } catch (const pluss::Error& e) {
    std::cout << "unstack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unstack: DataFrame::unstack: frame is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`DataFrame::stack`](stack.md): the general melt this method partially reverses.
- [`DataFrame::pivot_table`](pivot_table.md): the aggregating wide-reshape for
  ordinary (non-case-label) features, a related but distinct reshape.
- [`DataFrame::labels`](labels.md): building and inspecting the case-label levels
  `unstack()` operates on.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unsqueeze.html">
    <span class="label">Previous</span>
    <span class="title">unsqueeze</span>
  </a>
  <a class="next-link" href="update.html">
    <span class="label">Next</span>
    <span class="title">update</span>
  </a>
</div>

