<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3fc76c5c03d9 -->

# DataFrameFeatureAxisAccessor::prefix

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::prefix(std::string_view prefix) const
```

## What It Does

Prepends `prefix` to **every** feature name on the frame. Values, case labels,
and row order are all unaffected — only the names change.

- Applies to **every** feature, unconditionally — combine with
  [`like()`](like.md)/[`match()`](match.md) first (and rejoin) if only some
  features should be renamed.
- Values, case labels, and row order are completely unaffected.

## Parameters

**prefix** (`std::string_view`)

Text inserted before every existing feature name.

## Returns

`DataFrame`
    A new frame with every feature renamed to `prefix + original_name`.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Prefix every feature name on a mixed-kind frame.

<!-- example: table/reference/dataframe_feataxis/prefix_1.cpp -->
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

  auto out = orders.feataxis().prefix("raw_");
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
=================================================
     | raw_sales_units  raw_sales_price  raw_city
-------------------------------------------------
0    | 100              1.5              Accra   
1    | 120              2                Tema    
2    | 90               1.8              Kumasi  
-------------------------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/prefix_2.cpp -->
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
    auto out = bad.feataxis().prefix("raw_");
  } catch (const pluss::Error& e) {
    std::cout << "prefix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prefix: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_feataxis/prefix_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({90.0, 120.0, 100.0}))},
       {"sales_price", Shelf(pluss::make_series({1.8, 2.0, 1.5}))},
       {"city",        Shelf(pluss::make_note({"Kumasi", "Tema", "Accra"}))}});
  std::cout << orders; std::cout << "\n";

  auto out = orders.feataxis().prefix("raw_");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================================
     | sales_units  sales_price  city  
---------------------------------------
0    | 90           1.8          Kumasi
1    | 120          2            Tema  
2    | 100          1.5          Accra 
---------------------------------------
[3 cs x 3 feat]
=================================================
     | raw_sales_units  raw_sales_price  raw_city
-------------------------------------------------
0    | 90               1.8              Kumasi  
1    | 120              2                Tema    
2    | 100              1.5              Accra   
-------------------------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::suffix`](suffix.md): the mirror-image
  operation, appending instead of prepending.
- [`DataFrameLabelAccessor::rename`](../dataframe-label/rename.md): rename
  case-label *levels* rather than feature columns.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>

