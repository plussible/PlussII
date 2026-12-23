<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f448a4472ce0 -->

# DataFrameLabelAccessor::reset

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameLabelAccessor::reset(std::string case_feature = {}) const
DataFrame DataFrameLabelAccessor::reset(const DataFrame::ResetLabelOptions& options) const
```

## What It Does

Clears the case labels back to the default integer index. Unless dropped, the
old case-label values are first materialized back as ordinary feature
column(s). By default — with no name supplied — each level's own name is
kept (a named level keeps its name); pass an explicit name only when you want to override it.

- Calling `reset()` with no arguments keeps each level's own name (or falls
  back to `"level_"` + position for an unnamed level) — a named level keeps its name. Pass a non-empty
  `case_feature` string only when you want to override that name.
- `reset(DataFrame::ResetLabelOptions{})` with `options.names` left empty is
  equivalent to the no-argument single-string overload.
- On a structured frame, if `options.names` is non-empty it must have exactly
  one entry per level.
- With `drop = true`, the old case-label values are discarded — there's no way
  to recover them afterward.

## Parameters

**case_feature** (`std::string`, default `{}`, empty)

The name to give the restored feature column. Left empty (the default), each
level keeps its own name (or `"level_"` + its position, if the level itself
has no name). Pass a non-empty string to override that name — valid only when
there's exactly one case-label level (or an unstructured axis).

**options** (`const DataFrame::ResetLabelOptions&`)

`drop` (discard the old values entirely instead of restoring them as
features), `names` (one name per level, positionally — leave **empty** to keep
each level's own name instead of overriding it), and `prefix` (fallback prefix
for any level that has no name of its own).

## Returns

`DataFrame`
    A new frame with default integer case labels, and (unless `drop`) the old
    case-label values restored as feature column(s).

## Practical Examples

### Example 1

The default overload, called with no arguments, keeps each level's own name.

<!-- example: table/reference/dataframe_label/reset_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region", true); // drop_feature=true
  std::cout << labeled; std::cout << "\n";

  auto out = labeled.labels().reset();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
      | sales
-------------
east  | 100  
west  | 200  
east  | 150  
north | 90   
-------------
[4 cs x 1 feat]
====================
     | sales  region
--------------------
0    | 100    east  
1    | 200    west  
2    | 150    east  
3    | 90     north 
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Pass a name explicitly to override the level's own name.

<!-- example: table/reference/dataframe_label/reset_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region", true);
  auto out2 = labeled.labels().reset("custom_name");
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | sales  custom_name
-------------------------
0    | 100    east       
1    | 200    west       
2    | 150    east       
3    | 90     north      
-------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 3

`drop = true` discards the old values entirely.

<!-- example: table/reference/dataframe_label/reset_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region", true);
  auto out3 = labeled.labels().reset(DataFrame::ResetLabelOptions{.drop = true});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | sales
------------
0    | 100  
1    | 200  
2    | 150  
3    | 90   
------------
[4 cs x 1 feat]
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::set`](set.md): the operation `reset()` undoes.
- [`DataFrameLabelAccessor::drop`](drop.md): removes case-label levels without
  ever restoring them as features, even without `drop = true`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="repeated.html">
    <span class="label">Previous</span>
    <span class="title">repeated</span>
  </a>
  <a class="next-link" href="set.html">
    <span class="label">Next</span>
    <span class="title">set</span>
  </a>
</div>

