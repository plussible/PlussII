<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3c2acc7413c6 -->

# DataFrameLabelAccessor::values

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::values() const
```

## What It Does

Returns the frame's flat case labels as a `Shelf` — the same composite,
displayed value shown in the leftmost column of the frame's own printed
table, whether the frame is structured (multi-level), a plain custom axis, or
just the default integer index.

- For a structured (multi-level) frame, this returns the **joined composite**
  string, not any individual level — use [`part(name)`](part.md) or
  [`part(position)`](part.md) for a single level's own values.
- Always defined: every `DataFrame` has case labels of some kind, even if
  they're just the default integer index.

## Parameters

`None`

## Returns

`Shelf`
    The case labels, as a bare `Shelf`.

## Practical Examples

### Example 1

Read the case labels back out after promoting a feature to them.

<!-- example: table/reference/dataframe_label/values_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().values();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  west
2  east
3  north
ptype: Note
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/values_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().values();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  east
2  west
3  east
ptype: Note
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/values_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({200.0, 150.0, 90.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().values();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  east
2  north
3  east
ptype: Note
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::part`](part.md): a single structured level's own
  values, rather than the full composite.
- [`DataFrameLabelAccessor::has`](has.md): whether the case labels are
  structured at all.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unite.html">
    <span class="label">Previous</span>
    <span class="title">unite</span>
  </a>
</div>

