<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62f6c6a1c7b7 -->

# DataFrame::pivot_table

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameView DataFrame::pivot_table(std::string_view case_feature,
                                     std::string_view feature_feature,
                                     std::string_view value_feature,
                                     GroupOp op = GroupOp::Mean,
                                     bool dropnull_keys = true,
                                     bool render = false) const

DataFrameView DataFrame::pivot_table(const PivotTableOptions& options) const

DataFrameView DataFrame::pivot_table(pluss::RangeView<std::string_view> index_features,
                                     pluss::RangeView<std::string_view> column_features,
                                     pluss::RangeView<std::string_view> value_features,
                                     GroupOp op = GroupOp::Mean,
                                     bool dropna = true,
                                     bool render = false,
                                     bool sort = true) const

DataFrameView DataFrame::pivot_table(std::initializer_list<std::string_view> index_features,
                                     std::initializer_list<std::string_view> column_features,
                                     std::initializer_list<std::string_view> value_features,
                                     GroupOp op = GroupOp::Mean,
                                     bool dropna = true,
                                     bool render = false,
                                     bool sort = true) const
```

## What It Does



- `pivot_table()` returns a `DataFrameView`, so it integrates with normal rendering and `.show()` behavior
- multi-row pivots use the case axis natively; use `label().reset()` only when you explicitly want the row hierarchy back as ordinary features
- null cells render as `NULL`, consistent with the rest of the dataframe surface
- output feature names are flattened intentionally so the result stays a normal `DataFrame`

## Parameters

`None`

## Returns



## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Classic one-row-key, one-column-key pivot using the legacy overload.

<!-- example: table/reference/dataframe/pivot_table_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sales = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 1.0, 3.0, 5.0}))},
  });

  auto out = sales.pivot_table("city", "product", "units", DataFrame::GroupOp::Sum);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
      | Laptop  Phone
---------------------
Accra | 6       1    
Tema  | 3       5    
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

Default aggregation is `Mean`, not `Sum`.

<!-- example: table/reference/dataframe/pivot_table_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 1.0, 3.0, 5.0}))},
  });
  auto avg = sales.pivot_table("city", "product", "units");
  std::cout << avg; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
      | Laptop  Phone
---------------------
Accra | 3       1    
Tema  | 3       5    
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

Multiple row keys and multiple value features with one uniform aggregation.

<!-- example: table/reference/dataframe/pivot_table_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto detailed = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"quarter", Shelf(pluss::make_note({"Q1", "Q1", "Q2", "Q1", "Q2"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 3.0, 4.0, 1.0, 5.0}))},
      {"revenue", Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0, 50.0}))},
  });

  DataFrame::PivotTableOptions options;
  options.index = {"city", "quarter"};
  options.columns = {"product"};
  options.values = {"units", "revenue"};
  options.aggfuncs = {DataFrame::GroupOp::Sum};
  options.index_separator = " / ";

  auto multi = detailed.pivot_table(options);
  std::cout << multi; std::cout << "\n";
  return 0;
}
```

Output

```text
=================================================================================================
           | units_sum :: Laptop  units_sum :: Phone  revenue_sum :: Laptop  revenue_sum :: Phone
-------------------------------------------------------------------------------------------------
Accra / Q1 | 2                    3                   20                     30                  
Accra / Q2 | 4                    NULL                40                     NULL                
Tema / Q1  | 1                    NULL                10                     NULL                
Tema / Q2  | NULL                 5                   NULL                   50                  
-------------------------------------------------------------------------------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 4

Multiple aggregation functions applied uniformly to every selected value.

<!-- example: table/reference/dataframe/pivot_table_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto detailed = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"quarter", Shelf(pluss::make_note({"Q1", "Q1", "Q2", "Q1", "Q2"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 3.0, 4.0, 1.0, 5.0}))},
      {"revenue", Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0, 50.0}))},
  });
  DataFrame::PivotTableOptions multiagg;
  multiagg.index = {"city"};
  multiagg.columns = {"product"};
  multiagg.values = {"units", "revenue"};
  multiagg.aggfuncs = {
      DataFrame::GroupOp::Sum,
      DataFrame::GroupOp::Mean,
  };

  auto rich = detailed.pivot_table(multiagg);
  std::cout << rich; std::cout << "\n";
  return 0;
}
```

Output

```text
=================================================================================================
      | units_sum :: Laptop  units_sum :: Phone  units_mean :: Laptop  ...  revenue_mean :: Phone
-------------------------------------------------------------------------------------------------
Accra | 6                    3                   3                     ...  30                   
Tema  | 1                    5                   1                     ...  50                   
-------------------------------------------------------------------------------------------------
[2 cs x 8 feat]
```
<!-- /example -->

### Example 5

Use explicit `specs` when different value features need different reductions.

<!-- example: table/reference/dataframe/pivot_table_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema", "Tema"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Card", "Card", "Cash"}))},
      {"amount",  Shelf(pluss::make_series({20.0, 35.0, 10.0, 50.0, 40.0}))},
      {"status",  Shelf(pluss::make_note({"ok", "ok", "retry", "ok", "retry"}))},
  });

  DataFrame::PivotTableOptions mixed;
  mixed.index = {"city"};
  mixed.columns = {"channel"};
  mixed.specs = {
      {"amount_sum", "amount", DataFrame::GroupOp::Sum},
      {"status_mode", "status", DataFrame::GroupOp::Mode},
  };

  auto mixed_out = events.pivot_table(mixed);
  std::cout << mixed_out; std::cout << "\n";
  return 0;
}
```

Output

```text
========================================================================================
      | amount_sum :: Card  amount_sum :: Cash  status_mode :: Card  status_mode :: Cash
----------------------------------------------------------------------------------------
Accra | 20                  35                  ok                   ok                 
Tema  | 60                  40                  retry                retry              
----------------------------------------------------------------------------------------
[2 cs x 4 feat]
```
<!-- /example -->

### Example 6

`fill_value` and `margins` make the result closer to a spreadsheet pivot.

<!-- example: table/reference/dataframe/pivot_table_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto detailed = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"quarter", Shelf(pluss::make_note({"Q1", "Q1", "Q2", "Q1", "Q2"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 3.0, 4.0, 1.0, 5.0}))},
      {"revenue", Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0, 50.0}))},
  });
  DataFrame::PivotTableOptions options;
  options.index = {"city"};
  options.columns = {"quarter"};
  options.values = {"revenue"};
  options.aggfuncs = {DataFrame::GroupOp::Sum};
  options.fill_value = ShelfValue::HostAny::floating(0.0);
  options.margins = true;

  auto totaled = detailed.pivot_table(options);
  std::cout << totaled; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
      | Q1    Q2    All 
------------------------
Accra | 50    40    90  
Tema  | 10    50    60  
All   | 60    90    150 
------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 7

`dropna=false` keeps null key groups instead of discarding them.

<!-- example: table/reference/dataframe/pivot_table_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto null_keys = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Tema"}), pluss::make_series(std::vector<bool>{true, false, true, true}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 5.0, 1.0}))},
  });

  auto keep_null = null_keys.pivot_table("city",
                                         "product",
                                         "units",
                                         DataFrame::GroupOp::Sum,
                                         false);
  std::cout << keep_null; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
      | Laptop  Phone
---------------------
Accra | 2       NULL 
Tema  | NULL    6    
NULL  | 4       NULL 
---------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 8

Multi-column tuples flatten with `column_separator`, and custom names make wide outputs easier to read.

<!-- example: table/reference/dataframe/pivot_table_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto detailed = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"quarter", Shelf(pluss::make_note({"Q1", "Q1", "Q2", "Q1", "Q2"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 3.0, 4.0, 1.0, 5.0}))},
      {"revenue", Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0, 50.0}))},
  });
  DataFrame::PivotTableOptions flat;
  flat.index = {"city"};
  flat.columns = {"quarter", "product"};
  flat.specs = {
      {"units_total", "units", DataFrame::GroupOp::Sum},
  };
  flat.column_separator = " -> ";

  auto flattened = detailed.pivot_table(flat);
  std::cout << flattened; std::cout << "\n";
  return 0;
}
```

Output

```text
======================================================================================================
      | quarter=Q1 -> product~  quarter=Q1 -> product~  quarter=Q2 -> product~  quarter=Q2 -> product~
------------------------------------------------------------------------------------------------------
Accra | 2                       3                       4                       NULL                  
Tema  | 1                       NULL                    NULL                    5                     
------------------------------------------------------------------------------------------------------
[2 cs x 4 feat]
```
<!-- /example -->

### Example 9

Counting rows without naming a value feature explicitly.

<!-- example: table/reference/dataframe/pivot_table_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 1.0, 3.0, 5.0}))},
  });
  DataFrame::PivotTableOptions counts;
  counts.index = {"city"};
  counts.columns = {"product"};
  counts.aggfuncs = {DataFrame::GroupOp::Count};

  auto counted = sales.pivot_table(counts);
  std::cout << counted; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
      | Laptop  Phone
---------------------
Accra | 2       1    
Tema  | 1       1    
---------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 10

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/pivot_table_10.cpp -->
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
    auto r = df.pivot_table("nope", "city", "units");
    std::cout << "pivot_table: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::pivot_table: unknown index feature 'nope'
```
<!-- /example -->

### Example 11

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/pivot_table_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sales = DataFrame({
      {"city",    Shelf(pluss::make_note({"Accra", "Accra", "Accra", "Tema", "Tema"}))},
      {"product", Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Phone"}))},
      {"units",   Shelf(pluss::make_series({2.0, 4.0, 1.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    auto avg = bad.pivot_table("city", "product", "units");
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot_table: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::pivot`](pivot.md)
- [`DataFrame::group`](group.md)
- [`DataFrame::contingency`](contingency.md)
- [`DataFrame::stack`](stack.md)

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot.html">
    <span class="label">Previous</span>
    <span class="title">pivot</span>
  </a>
  <a class="next-link" href="place.html">
    <span class="label">Next</span>
    <span class="title">place</span>
  </a>
</div>

