<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3a69869c1ec5 -->

# DataFrameFeatureAxisAccessor::series

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::series() const
```

## What It Does

Selects every feature whose `Shelf` kind is `Series` (numeric or boolean) —
dropping text (`Note`) and temporal (`Timeline`/`TimeIndex`) features. Case
labels and row order are preserved unchanged.

- If no feature is `Series`-kind, the result has zero features but the same
  case labels and row count.
- `Series` covers every numeric and boolean dtype alike — there's no further
  split by scalar type here.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with only the `Series`-kind features; same case labels and
    rows as the source.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep only the numeric features out of a mixed frame.

<!-- example: table/reference/dataframe_feataxis/series_1.cpp -->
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

  auto out = orders.feataxis().series();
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
===============================
     | sales_units  sales_price
-------------------------------
0    | 100          1.5        
1    | 120          2          
2    | 90           1.8        
-------------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

A boolean feature counts as `Series` too, so it survives alongside numeric features.

<!-- example: table/reference/dataframe_feataxis/series_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"in_stock",     Shelf(pluss::make_series({true, false, true}))}});

  auto out = orders.feataxis().series();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============================
     | sales_units  in_stock
----------------------------
0    | 100          true    
1    | 120          false   
2    | 90           true    
----------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/series_3.cpp -->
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
    auto out = bad.feataxis().series();
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
series: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::note`](note.md),
  [`DataFrameFeatureAxisAccessor::timeline`](timeline.md): the analogous
  filters for the other two payload kinds.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prefix.html">
    <span class="label">Previous</span>
    <span class="title">prefix</span>
  </a>
  <a class="next-link" href="suffix.html">
    <span class="label">Next</span>
    <span class="title">suffix</span>
  </a>
</div>

