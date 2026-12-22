<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41aa0a89c5a7 -->

# AtlasLabelAccessor::set

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasLabelAccessor::set(const pluss::table::Shelf& labels) const
```

## What It Does

Attaches depth labels, one for each frame, and returns the labelled atlas. Existing labels are replaced. The labels can be text, numbers or timeline values.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | A `Shelf` with one value for each frame. |

## Returns

An `Atlas` with the labels set; the frames are shared, not copied.

## Errors

Raises `pluss::Error` when the count of labels differs from the depth, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Text labels.

<!-- example: table/reference/atlas_label/set_1.cpp -->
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
  std::cout << data.label().set(Shelf(pluss::make_note({"mon", "tue"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
ptype: Note
```
<!-- /example -->

### Example 2

Number labels.

<!-- example: table/reference/atlas_label/set_2.cpp -->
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
  std::cout << data.label().set(Shelf(pluss::make_series({2024.0, 2025.0}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2024
1  2025
ptype: Series
```
<!-- /example -->

### Example 3

Timeline labels.

<!-- example: table/reference/atlas_label/set_3.cpp -->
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
  std::cout << data.label().set(Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2024-01-01
1  2024-02-01
ptype: Timeline
```
<!-- /example -->

### Example 4

Labels replace the ones already there.

<!-- example: table/reference/atlas_label/set_4.cpp -->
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
  std::cout << data.label().set(Shelf(pluss::make_note({"a", "b", "c"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 5

An error: one label for each frame is needed.

<!-- example: table/reference/atlas_label/set_5.cpp -->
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
  try {
    std::cout << data.label().set(Shelf(pluss::make_note({"mon"}))).label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Atlas: axis0 labels length must equal depth
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/set_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().set(Shelf(pluss::make_note({"mon"}))).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`has`](has.md): a neighbour
- [`values`](values.md): a neighbour
- [`range`](range.md): a neighbour
- [`reset`](reset.md): a neighbour
- [`sort`](sort.md): a neighbour
- [`align`](align.md): a neighbour
- [`find`](find.md): a neighbour
- [`pos`](pos.md): a neighbour
- [`slice`](slice.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reset.html">
    <span class="label">Previous</span>
    <span class="title">reset</span>
  </a>
  <a class="next-link" href="slice.html">
    <span class="label">Next</span>
    <span class="title">slice</span>
  </a>
</div>
