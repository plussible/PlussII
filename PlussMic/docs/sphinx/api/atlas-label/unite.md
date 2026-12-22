<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b256071f1a3 -->

# AtlasLabelAccessor::unite

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Shelf pluss::table::AtlasLabelAccessor::unite(const pluss::table::Shelf& other) const
```

## What It Does

Gives the labels that are in the atlas's labels or in `other`, each once. The atlas's labels are those of [`values`](values.md): positions when none were set.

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

Labels in either.

<!-- example: table/reference/atlas_label/unite_1.cpp -->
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
  std::cout << data.label().unite(other) << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
3  thu
Name: unite, ptype: Note
```
<!-- /example -->

### Example 2

With number labels.

<!-- example: table/reference/atlas_label/unite_2.cpp -->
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
  std::cout << data.label().unite(other) << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  40
Name: unite, ptype: Series
```
<!-- /example -->

### Example 3

An atlas without labels uses positions `0, 1, 2`.

<!-- example: table/reference/atlas_label/unite_3.cpp -->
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
  std::cout << data.label().unite(other) << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  5
Name: unite, ptype: Series
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/unite_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().unite(Shelf(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unite: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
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
  <a class="prev-link" href="symdiff.html">
    <span class="label">Previous</span>
    <span class="title">symdiff</span>
  </a>
  <a class="next-link" href="values.html">
    <span class="label">Next</span>
    <span class="title">values</span>
  </a>
</div>
