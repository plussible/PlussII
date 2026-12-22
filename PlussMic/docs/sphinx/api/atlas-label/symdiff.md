<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b04d98b8a1db -->

# AtlasLabelAccessor::symdiff

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Shelf pluss::table::AtlasLabelAccessor::symdiff(const pluss::table::Shelf& other) const
```

## What It Does

Gives the labels that are in exactly one of the atlas's labels and `other`. The atlas's labels are those of [`values`](values.md): positions when none were set.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The other set of labels, a `Shelf`. |

## Returns

A `Shelf` of labels.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Labels in exactly one.

<!-- example: table/reference/atlas_label/symdiff_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  const auto other = Shelf(pluss::make_note({"tue", "thu"}));
  std::cout << data.label().symdiff(other) << "\n";
  return 0;
}
```

Output

```text
0  mon
1  wed
2  thu
Name: symdiff, ptype: Note
```
<!-- /example -->

### Example 2

With number labels.

<!-- example: table/reference/atlas_label/symdiff_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_series({10.0, 20.0, 30.0})));
  const auto other = Shelf(pluss::make_series({20.0, 40.0}));
  std::cout << data.label().symdiff(other) << "\n";
  return 0;
}
```

Output

```text
0  10
1  30
2  40
Name: symdiff, ptype: Series
```
<!-- /example -->

### Example 3

An atlas without labels uses positions `0, 1, 2`.

<!-- example: table/reference/atlas_label/symdiff_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto other = Shelf(pluss::make_series({1.0, 5.0}));
  std::cout << data.label().symdiff(other) << "\n";
  return 0;
}
```

Output

```text
0  0
1  5
Name: symdiff, ptype: Series
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/symdiff_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().symdiff(Shelf(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "symdiff: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
symdiff: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`has`](has.md): a neighbour
- [`values`](values.md): a neighbour
- [`set`](set.md): a neighbour
- [`range`](range.md): a neighbour
- [`reset`](reset.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`align`](align.md): a neighbour
- [`find`](find.md): a neighbour
- [`pos`](pos.md): a neighbour
- [`slice`](slice.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="unite.html">
    <span class="label">Next</span>
    <span class="title">unite</span>
  </a>
</div>
