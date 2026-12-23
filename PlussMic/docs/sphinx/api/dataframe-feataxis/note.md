<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 02292526d20b -->

# DataFrameFeatureAxisAccessor::note

[Back to DataFrameFeatureAxisAccessor API Reference](../../dataframe_feataxis_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameFeatureAxisAccessor::note() const
```

## What It Does

Selects every feature whose `Shelf` kind is `Note` (text) — dropping numeric
(`Series`) and temporal (`Timeline`/`TimeIndex`) features. Case labels and row
order are preserved unchanged.

- If no feature is `Note`-kind, the result has zero features but the same
  case labels and row count.
- Feature order among the survivors matches their original order in the
  source frame.

## Parameters

`None`

## Returns

`DataFrame`
    A new frame with only the `Note`-kind features; same case labels and rows
    as the source.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Keep only the text feature out of a mixed frame.

<!-- example: table/reference/dataframe_feataxis/note_1.cpp -->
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

  auto out = orders.feataxis().note();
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
=============
     | city  
-------------
0    | Accra 
1    | Tema  
2    | Kumasi
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

Call `note()` on a frame with no `Note`-kind feature at all.

<!-- example: table/reference/dataframe_feataxis/note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"sales_units", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
       {"sales_price", Shelf(pluss::make_series({1.5, 2.0, 1.8}))}});

  auto out = readings.feataxis().note();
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

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe_feataxis/note_3.cpp -->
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
    auto out = bad.feataxis().note();
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrameFeatureAxisAccessor::series`](series.md),
  [`DataFrameFeatureAxisAccessor::timeline`](timeline.md): the analogous
  filters for the other two payload kinds.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="prefix.html">
    <span class="label">Next</span>
    <span class="title">prefix</span>
  </a>
</div>

