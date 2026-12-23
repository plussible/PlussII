<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6d291252f594 -->

# DataFrameLabelAccessor::codes

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameLabelAccessor::codes() const
```

## What It Does

Factorizes the case labels into integer codes, in first-occurrence order (the
first distinct value seen gets code `0`, the next new value gets `1`, and so
on). For a structured (multi-level) frame, each level is factorized
**independently**, producing one integer column per level. For an unstructured
frame, the whole flat case-label shelf is factorized into a single `label`
column.

- Codes are per-level for structured frames; there is no shared numbering
  across levels.
- The result's own case labels are the source's case labels, unchanged — only
  the feature columns differ.

## Parameters

`None`

## Returns

`DataFrame`
    One column per case-label level (or a single `label` column if
    unstructured), each holding that level's factorized codes; case labels on
    the result match the source's own case labels.

## Practical Examples

### Example 1

Factorize a 2-level structured case axis.

<!-- example: table/reference/dataframe_label/codes_1.cpp -->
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
  std::cout << grouped; std::cout << "\n";

  auto out = grouped.labels().codes();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
            | sales
-------------------
east/Boston | 10   
east/NYC    | 20   
west/LA     | 30   
west/SF     | 40   
-------------------
[4 cs x 1 feat]
==========================
            | region  city
--------------------------
east/Boston | 0       0   
east/NYC    | 0       1   
west/LA     | 1       2   
west/SF     | 1       3   
--------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Factorize an unstructured, single flat case axis — one built by [`set(const Shelf&)`](set.md) rather than by promoting a named feature.

<!-- example: table/reference/dataframe_label/codes_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto tagged = orders.labels().set(Shelf(pluss::make_note({"r1", "r2", "r3", "r4"})));

  auto out2 = tagged.labels().codes();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | label
------------
r1   | 0    
r2   | 1    
r3   | 2    
r4   | 3    
------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/codes_3.cpp -->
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
  std::cout << grouped; std::cout << "\n";

  auto out = grouped.labels().codes();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
            | sales
-------------------
west/SF     | 40   
west/LA     | 30   
east/NYC    | 20   
east/Boston | 10   
-------------------
[4 cs x 1 feat]
==========================
            | region  city
--------------------------
west/SF     | 0       0   
west/LA     | 0       1   
east/NYC    | 1       2   
east/Boston | 1       3   
--------------------------
[4 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::levels`](levels.md): the corresponding distinct
  values each level's codes index into.
- [`DataFrameLabelAccessor::depth`](depth.md): how many leading levels are
  jointly sorted.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cast.html">
    <span class="label">Previous</span>
    <span class="title">cast</span>
  </a>
  <a class="next-link" href="depth.html">
    <span class="label">Next</span>
    <span class="title">depth</span>
  </a>
</div>

