<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c5aad472cb43 -->

# DataFrame::feataxis

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameFeatureAxisAccessor DataFrame::feataxis() const
```

## What It Does

Enters a small, dedicated accessor for selecting or renaming features by *name
pattern* or by *payload kind*, rather than by an explicit list. `feataxis()` itself
does nothing but bind the accessor to the current frame — the actual work happens on
the accessor it returns, which exposes exactly seven methods:

- `like(needle, case_sensitive = true)`: keep features whose name contains `needle`.
- `match(pattern)`: keep features whose name matches an ECMAScript regex.
- `series()` / `note()` / `timeline()`: keep features of one particular `Shelf` kind.
- `prefix(text)` / `suffix(text)`: rename **every** feature on the frame by prepending
  or appending `text` to its name.

This complements [`features(names)`](features.md), which selects an explicit,
already-known list of names — `feataxis()` is for the "I don't want to spell out every
name" case: selecting all the `"score_"`-prefixed columns, or every numeric feature,
without listing them one by one.

Every one of the accessor's seven methods has its own dedicated, example-rich
reference page — start at the
[DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)
and use its left sidebar to jump straight to any method.

- `.like()` and `.match()` operate on **feature names**, not on the text values inside
  `Note` columns — pattern-matching a column's text contents is a job for
  [`nt()`](nt.md)'s own text methods instead.
- `.prefix()` / `.suffix()` rename every feature on the frame unconditionally; there is
  no selective "rename only these columns" mode on this accessor — for that, see
  [`rename()`](rename.md).
- `feataxis()` deliberately does not expose a name-existence check or a positional
  setter; use [`get(name).has_value()`](get.md) to check whether a feature exists, and
  [`rename()`](rename.md) for a full positional name replacement.
- An invalid regex passed to `.match()` throws with the message
  `"DataFrame::feataxis().match: invalid regex '<pattern>': <reason>"`.

## Parameters

`feataxis()` itself takes no parameters. See each accessor method's own signature
above for what it accepts.

## Returns

`DataFrameFeatureAxisAccessor`
    A lightweight accessor bound to the current frame. Every method it exposes returns
    a new `DataFrame` (a selected subset, or the same columns under new names); the
    source frame is never mutated.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Select every feature whose name contains a substring.

<!-- example: table/reference/dataframe/feataxis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto stats = DataFrame({
      {"id",          Shelf(pluss::make_series({1, 2, 3}))},
      {"sales_2023",  Shelf(pluss::make_series({100.0, 150.0, 120.0}))},
      {"sales_2024",  Shelf(pluss::make_series({110.0, 130.0, 140.0}))},
      {"region",      Shelf(pluss::make_note({"East", "West", "East"}))},
  });
  std::cout << stats; std::cout << "\n";
  auto sales_only = stats.feataxis().like("sales");
  std::cout << sales_only; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================================
     | id    sales_2023  sales_2024  region
-------------------------------------------
0    | 1     100         110         East  
1    | 2     150         130         West  
2    | 3     120         140         East  
-------------------------------------------
[3 cs x 4 feat]
=============================
     | sales_2023  sales_2024
-----------------------------
0    | 100         110       
1    | 150         130       
2    | 120         140       
-----------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Select every numeric feature by payload kind.

<!-- example: table/reference/dataframe/feataxis_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stats = DataFrame({
      {"id",          Shelf(pluss::make_series({1, 2, 3}))},
      {"sales_2023",  Shelf(pluss::make_series({100.0, 150.0, 120.0}))},
      {"sales_2024",  Shelf(pluss::make_series({110.0, 130.0, 140.0}))},
      {"region",      Shelf(pluss::make_note({"East", "West", "East"}))},
  });
  auto numeric_only = stats.feataxis().series();
  std::cout << numeric_only; std::cout << "\n";
  return 0;
}
```

Output

```text
===================================
     | id    sales_2023  sales_2024
-----------------------------------
0    | 1     100         110       
1    | 2     150         130       
2    | 3     120         140       
-----------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

Rename every feature at once with a prefix.

<!-- example: table/reference/dataframe/feataxis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stats = DataFrame({
      {"id",          Shelf(pluss::make_series({1, 2, 3}))},
      {"sales_2023",  Shelf(pluss::make_series({100.0, 150.0, 120.0}))},
      {"sales_2024",  Shelf(pluss::make_series({110.0, 130.0, 140.0}))},
      {"region",      Shelf(pluss::make_note({"East", "West", "East"}))},
  });
  auto renamed = stats.feataxis().prefix("q_");
  std::cout << renamed; std::cout << "\n";
  return 0;
}
```

Output

```text
=================================================
     | q_id  q_sales_2023  q_sales_2024  q_region
-------------------------------------------------
0    | 1     100           110           East    
1    | 2     150           130           West    
2    | 3     120           140           East    
-------------------------------------------------
[3 cs x 4 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/feataxis_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stats = DataFrame({
      {"id",          Shelf(pluss::make_series({1, 2, 3}))},
      {"sales_2023",  Shelf(pluss::make_series({100.0, 150.0, 120.0}))},
      {"sales_2024",  Shelf(pluss::make_series({110.0, 130.0, 140.0}))},
      {"region",      Shelf(pluss::make_note({"East", "West", "East"}))},
  });
  DataFrame bad;
  try {
    auto renamed = bad.feataxis().prefix("q_");
  } catch (const pluss::Error& e) {
    std::cout << "feataxis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
feataxis: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::features`](features.md): select an explicit, already-known list of
  feature names instead of a pattern or kind.
- [`DataFrame::rename`](rename.md): full positional replacement of every feature name,
  when `.prefix()` / `.suffix()` aren't the transform you need.
- [`DataFrame::nt`](nt.md): text-value operations on `Note` columns' *contents*,
  as opposed to `feataxis()`'s operations on feature *names*.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="factor.html">
    <span class="label">Previous</span>
    <span class="title">factor</span>
  </a>
  <a class="next-link" href="features.html">
    <span class="label">Next</span>
    <span class="title">features</span>
  </a>
</div>

