<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 631b53779d01 -->

# DataFrameLabelAccessor::levels

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameLabelAccessor::levels() const
```

## What It Does

Lists the distinct values of each case-label level, one column per level, in
first-occurrence order — the values that [`codes()`](codes.md)'s integer
codes index into. For an unstructured frame, this is a single `label` column of
the flat case-label shelf's own distinct values.

Levels naturally hold different numbers of distinct values; shorter columns
are padded to match the longest one.

- The padding cells are a genuine empty string, not `"NULL"` — don't confuse
  a padded blank with an actual null case-label value. A real null *within* a
  level's own distinct values (if `dropnull` behavior ever let one through)
  would still print as `"NULL"`; only the trailing padding is blank.
- Case labels on the result are always the default integer index, regardless
  of the source frame's own case labels.

## Parameters

`None`

## Returns

`DataFrame`
    One column per level (or a single `label` column if unstructured), holding
    that level's distinct values, default integer case labels.

## Practical Examples

### Example 1

Distinct values per level, with `region` shorter than `city`.

<!-- example: table/reference/dataframe_label/levels_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto out = grouped.labels().levels();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  city  
---------------------
0    | east    Boston
1    | west    NYC   
2    |         LA    
3    |         SF    
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/levels_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "west", "east", "east"}))},
       {"city",   Shelf(pluss::make_note({"SF", "LA", "NYC", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({40.0, 30.0, 20.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto out = grouped.labels().levels();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  city  
---------------------
0    | west    SF    
1    | east    LA    
2    |         NYC   
3    |         Boston
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/levels_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "west", "east"}))},
       {"city",   Shelf(pluss::make_note({"NYC", "LA", "SF", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({20.0, 30.0, 40.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");

  auto out = grouped.labels().levels();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=====================
     | region  city  
---------------------
0    | east    NYC   
1    | west    LA    
2    |         SF    
3    |         Boston
---------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::codes`](codes.md): the integer codes that index
  into these same distinct values.
- [`DataFrameLabelAccessor::names`](names.md): the level names these columns
  are titled after.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isnull.html">
    <span class="label">Previous</span>
    <span class="title">isnull</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>

