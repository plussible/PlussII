<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f045d3a1e086 -->

# DataFrameLabelAccessor::find

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::find(const Shelf& targets) const
```

## What It Does

For each value in `targets`, looks up the position of its **first** occurrence
among the case labels — `-1` if that value never appears. Unlike
[`pos()`](pos.md), which returns every match for a single value, `find()`
returns exactly one position (or `-1`) per target, for potentially many
targets at once.

- Only the **first** matching position is ever returned per target, even if
  the case labels have more than one match.
- The result is displayed against `targets`, not against this accessor's own
  case labels — so a target with no match still gets a row, labeled by that
  target value, holding `-1`.

## Parameters

**targets** (`const Shelf&`)

The values to look up, in the order you want positions back.

## Returns

`Shelf`
    One `Int64` position per target (`-1` if not found), `display_name`
    `"find"`, displayed against `targets` themselves.

## Practical Examples

### Example 1

Look up three target values, one of which isn't present.

<!-- example: table/reference/dataframe_label/find_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto targets = Shelf(pluss::make_note({"west", "north", "south"}));
  auto out = labeled.labels().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 west  1
north  3
south  -1
Name: find, ptype: Series
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/find_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto targets = Shelf(pluss::make_note({"south", "north", "west"}));
  auto out = labeled.labels().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
south  -1
north  0
 west  2
Name: find, ptype: Series
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/find_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({200.0, 150.0, 90.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto targets = Shelf(pluss::make_note({"north", "south", "west"}));
  auto out = labeled.labels().find(targets);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
north  2
south  -1
 west  0
Name: find, ptype: Series
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::pos`](pos.md): all matching positions for a single
  value, rather than the first match for each of several targets.
- [`DataFrameLabelAccessor::slice`](slice.md): a label-value-bounded range
  instead of individual lookups.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>

