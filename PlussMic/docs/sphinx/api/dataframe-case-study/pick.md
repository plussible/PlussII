<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eff6de7f78a9 -->

# DataFrameCaseStudyAccessor::pick

[Back to DataFrameCaseStudyAccessor API Reference](../../dataframe_case_study_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameCaseStudyAccessor::pick(const DataFrame::CasePick& pick) const
```

## What It Does

Selects rows from a named, possibly multi-level case axis. Unlike `labels()`, which
searches the rendered case-axis key, `pick()` can constrain one named level, several
named levels, or the complete ordered key. All supplied constraints are combined with
logical AND. At least one row must match.

- `pick()` is the right terminal once case levels have been created with
  `label().set({...names...})`; use [`labels()`](labels.md) for a flat (single-string)
  case axis instead.
- Use exactly one of the three selector forms per call — mixing `label`/`value` with
  `names`/`values`, for example, is not a supported combination.
- A selector that matches no rows is an error, the same as an unknown key on
  [`labels()`](labels.md) — `pick()` never returns an unexpected zero-case frame.

## Parameters

**pick** (`const DataFrame::CasePick&`)

The constraint to apply, using exactly one selector form (see CasePick Options
below). An empty `CasePick` (no selector form populated) is an error.

## Returns

`DataFrame`
    A new frame containing every case that satisfies every supplied constraint. If
    `drop` is set, the matched level(s) are removed from the result's case axis;
    otherwise every original level is retained.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Match one named level; every row sharing that level's value is kept.

<!-- example: table/reference/dataframe_case_study/pick_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});

  auto west = frame.case_study().pick(
      DataFrame::CasePick{.label = "region", .value = "West"});
  std::cout << west; std::cout << "\n";
  return 0;
}
```

Output

```text
================
         | sales
----------------
West101 | 3    
West102 | 5    
----------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 2

A full key, in the frame's case-level order, matches exactly one row.

<!-- example: table/reference/dataframe_case_study/pick_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto exact = frame.case_study().pick(
      DataFrame::CasePick{.key = {"East", "201"}});
  std::cout << exact; std::cout << "\n";
  return 0;
}
```

Output

```text
================
         | sales
----------------
East201 | 8    
----------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

`drop = true` removes the matched level(s) from the result's case axis.

<!-- example: table/reference/dataframe_case_study/pick_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto stripped = frame.case_study().pick(DataFrame::CasePick{
      .names = {"region", "account"},
      .values = {"West", "101"},
      .drop = true,
  });
  std::cout << stripped; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
0    | 3    
------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Several named constraints are paired positionally and combined with logical AND.

<!-- example: table/reference/dataframe_case_study/pick_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto west_102 = frame.case_study().pick(DataFrame::CasePick{
      .names = {"region", "account"},
      .values = {"West", "102"},
  });
  std::cout << west_102; std::cout << "\n";
  return 0;
}
```

Output

```text
================
         | sales
----------------
West102 | 5    
----------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 5

`drop` removes only the level(s) used by the selector — the unused level survives as the result's (now single-level) case axis.

<!-- example: table/reference/dataframe_case_study/pick_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  auto west_without_region = frame.case_study().pick(DataFrame::CasePick{
      .label = "region",
      .value = "West",
      .drop = true,
  });
  std::cout << west_without_region; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
101  | 3    
102  | 5    
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 6

Each named level requires exactly one paired value; a length mismatch fails before any row is examined.

<!-- example: table/reference/dataframe_case_study/pick_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  try {
    (void)frame.case_study().pick(DataFrame::CasePick{
        .names = {"region", "account"},
        .values = {"West"},
    });
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::case_study: names/values length mismatch
```
<!-- /example -->

### Example 7

A full key must cover every case level, in order.

<!-- example: table/reference/dataframe_case_study/pick_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  try {
    (void)frame.case_study().pick(
        DataFrame::CasePick{.key = {"West"}});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
DataFrame::case_study: full key length must match case-label count
```
<!-- /example -->

### Example 8

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_case_study/pick_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"region", Shelf(pluss::make_note({"West", "West", "East"}))},
      {"account", Shelf(pluss::make_note({"101", "102", "201"}))},
      {"sales", Shelf(pluss::make_series({3, 5, 8}))},
  }).labels().set({"region", "account"});
  DataFrame bad;
  try {
    auto west = bad.case_study().pick(
        DataFrame::CasePick{.label = "region", .value = "West"});
  } catch (const pluss::Error& e) {
    std::cout << "pick: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pick: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameCaseStudyAccessor::labels`](labels.md): select by the rendered case-axis
  key as a single string, rather than by named level.
- [`DataFrame::labels`](../dataframe/labels.md): create the structured, multi-level case
  axis that `pick()` operates on, via `label().set({...names...})`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="labels.html"><span class="label">Previous</span><span class="title">labels</span></a>
  <a class="next-link" href="slice.html"><span class="label">Next</span><span class="title">slice</span></a>
</div>

