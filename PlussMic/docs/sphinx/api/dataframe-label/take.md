<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d0022e35c1c -->

# DataFrameLabelAccessor::take

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::take(pluss::RangeView<std::int64_t> indices) const
```

## What It Does

Selects case-label values at the given positions, in the order given —
positions may repeat or appear out of order. Returns the selected **values**
as a bare `Shelf`, not the corresponding `DataFrame` rows.

- Returns the case-label **values** only — if you need the matching
  `DataFrame` rows, use [`DataFrame::take`](../dataframe/take.md) on the frame
  itself with the same indices.
- Positions may repeat; there's no requirement that `indices` be sorted or
  unique.

## Parameters

**indices** (`pluss::RangeView<std::int64_t>`)

Positions to select, in the order you want them back.

## Returns

`Shelf`
    The case-label values at those positions, plain default integer index.

## Practical Examples

### Example 1

Select positions out of order, including a repeat-free selection.

<!-- example: table/reference/dataframe_label/take_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().take({2, 0, 3});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  east
2  north
ptype: Note
```
<!-- /example -->

### Example 2

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/take_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"north", "east", "west", "east"}))},
       {"sales",  Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().take({2, 0, 3});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  west
1  north
2  east
ptype: Note
```
<!-- /example -->

### Example 3

The same call with the first entry moved to the end.

<!-- example: table/reference/dataframe_label/take_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "east", "north", "east"}))},
       {"sales",  Shelf(pluss::make_series({200.0, 150.0, 90.0, 100.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().take({2, 0, 3});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  north
1  west
2  east
ptype: Note
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::slice`](slice.md): a contiguous positional or
  label-bounded range, instead of an arbitrary position list.
- [`DataFrame::take`](../dataframe/take.md): the frame-level counterpart that
  selects whole rows.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="symdiff.html">
    <span class="label">Previous</span>
    <span class="title">symdiff</span>
  </a>
  <a class="next-link" href="unite.html">
    <span class="label">Next</span>
    <span class="title">unite</span>
  </a>
</div>

