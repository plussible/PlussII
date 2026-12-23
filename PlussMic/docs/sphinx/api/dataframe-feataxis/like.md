<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b5f896e19043 -->

# DataFrameFeatureAxisAccessor::like

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::like(std::string_view needle, bool case_sensitive = true) const
```

## What It Does

Selects every feature whose **name** contains `needle` as a substring —
matching against feature names, not their values. Case labels and row order
are preserved unchanged.

- Matches feature **names**, never cell values.
- A `needle` that matches nothing returns a frame with zero features but the
  same case labels and row count — it doesn't throw.
- Use [`match()`](match.md) instead for full regular-expression matching.

## Parameters

**needle** (`std::string_view`)

Substring to search for within feature names.

**case_sensitive** (`bool`, default `true`)

When `false`, both `needle` and each feature name are lowercased before
comparing.

## Returns

`DataFrame`
    A new frame with only the matching features; same case labels and rows as
    the source.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Select every feature whose name contains `"units"`.

<!-- example: table/reference/dataframe_feataxis/like_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().like("units");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================================
     | sales_units  sales_price  city  
---------------------------------------
0    | 100          1.5          Accra 
1    | 120          2            Tema  
2    | 90           1.8          Kumasi
---------------------------------------
[3 cs x 3 feat]
==================
     | sales_units
------------------
0    | 100        
1    | 120        
2    | 90         
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Pass `case_sensitive = false` to match regardless of case.

<!-- example: table/reference/dataframe_feataxis/like_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))}});

  auto out = orders.feataxis().like("UNITS", false);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | sales_units
------------------
0    | 100        
1    | 120        
2    | 90         
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

A `needle` that matches no feature name returns a zero-feature frame instead of throwing.

<!-- example: table/reference/dataframe_feataxis/like_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))}});

  auto out = orders.feataxis().like("quantity");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====
    
----
0   
1   
2   
----
[3 cs x 0 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/like_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))},
       {"city",        Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))}});
  DataFrame bad;
  try {
    auto out = bad.feataxis().like("units");
  } catch (const pluss::Error& e) {
    std::cout << "like: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
like: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::match`](match.md): regex-based feature
  selection, for patterns a plain substring search can't express.
- [`DataFrame::features`](../dataframe/features.md): select by exact name(s)
  instead of a substring or pattern.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="match.html">
    <span class="label">Next</span>
    <span class="title">match</span>
  </a>
</div>

