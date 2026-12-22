<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0ce5a85b0e92 -->

# AtlasLabelAccessor::range

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasLabelAccessor::range() const
```

## What It Does

Labels the frames with their positions `0, 1, 2, ...`, replacing any labels. It is the way to make positions explicit.

## Parameters

None.

## Returns

An `Atlas` with whole number labels.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Number an unlabelled atlas.

<!-- example: table/reference/atlas_label/range_1.cpp -->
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
  std::cout << data.label().range().label().values() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
ptype: Series
```
<!-- /example -->

### Example 2

Replace text labels.

<!-- example: table/reference/atlas_label/range_2.cpp -->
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
  std::cout << data.label().range().label().values() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series
```
<!-- /example -->

### Example 3

The atlas is otherwise unchanged.

<!-- example: table/reference/atlas_label/range_3.cpp -->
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
  std::cout << data.label().range().depth() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/range_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().range().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "range: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
range: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`has`](has.md): a neighbour
- [`values`](values.md): a neighbour
- [`set`](set.md): a neighbour
- [`reset`](reset.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`align`](align.md): a neighbour
- [`find`](find.md): a neighbour
- [`pos`](pos.md): a neighbour
- [`slice`](slice.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pos.html">
    <span class="label">Previous</span>
    <span class="title">pos</span>
  </a>
  <a class="next-link" href="reset.html">
    <span class="label">Next</span>
    <span class="title">reset</span>
  </a>
</div>
