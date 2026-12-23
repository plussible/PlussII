<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5e7651588817 -->

# DataFrameLabelAccessor::part

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::part(std::string_view name) const
Shelf DataFrameLabelAccessor::part(std::int64_t position) const
```

## What It Does

Reads a single case-label level's own values, by name or by position, from a
structured (multi-level) frame. Requires `has()` to be `true`; calling this on
an unstructured frame throws.

- Throws if the frame isn't structured (`has()` is `false`) — there's no level
  to read from a flat or default case axis.
- The returned `Shelf` carries no display labels of its own; it prints with a
  plain default integer index, same as any other freestanding `Shelf`.

## Parameters

**name** (`std::string_view`, one overload)

The level's name, as returned by [`names()`](names.md).

**position** (`std::int64_t`, one overload)

The level's position (0-based; negative counts back from the end).

## Returns

`Shelf`
    That level's own values — not the composite case label, just this one
    level's contribution to it.

## Practical Examples

### Example 1

Read each level of a 2-level structured frame, by name and by position.

<!-- example: table/reference/dataframe_label/part_1.cpp -->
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

  auto region_by_name = grouped.labels().part("region");
  std::cout << region_by_name; std::cout << "\n";

  auto city_by_position = grouped.labels().part(1);
  std::cout << city_by_position; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  east
2  west
3  west
Name: region, ptype: Note

0  Boston
1  NYC
2  LA
3  SF
Name: city, ptype: Note
```
<!-- /example -->

### Example 2

Use a negative position to count back from the last level.

<!-- example: table/reference/dataframe_label/part_2.cpp -->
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
  auto city_by_negative_position = grouped.labels().part(-1);
  std::cout << city_by_negative_position; std::cout << "\n";
  return 0;
}
```

Output

```text
0  Boston
1  NYC
2  LA
3  SF
Name: city, ptype: Note
```
<!-- /example -->

### Example 3

Call `part()` on an unstructured frame, to see it throw.

<!-- example: table/reference/dataframe_label/part_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  std::cout << orders.labels().has();

  try {
    auto out = orders.labels().part("region");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
0DataFrame::caselbl: current DataFrame has no case levels
```
<!-- /example -->

### Example 4

Ask for a level name that doesn't exist on an otherwise structured frame.

<!-- example: table/reference/dataframe_label/part_4.cpp -->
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
  try {
    auto out = grouped.labels().part("country");
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::caselbl: unknown case level 'country'
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::values`](values.md): the full composite case label,
  as opposed to one level's contribution.
- [`DataFrameLabelAccessor::names`](names.md): the level names usable with the
  by-name overload.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="order.html">
    <span class="label">Previous</span>
    <span class="title">order</span>
  </a>
  <a class="next-link" href="pos.html">
    <span class="label">Next</span>
    <span class="title">pos</span>
  </a>
</div>

