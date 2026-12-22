<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3f59b5819232 -->

# AtlasLabelAccessor::pos

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Shelf pluss::table::AtlasLabelAccessor::pos(double value) const
pluss::table::Shelf pluss::table::AtlasLabelAccessor::pos(std::string_view value) const
pluss::table::Shelf pluss::table::AtlasLabelAccessor::pos(const char* value) const
```

## What It Does

Gives the positions of one label: a number, or text. A label that appears more than once gives every position; one that does not appear raises.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The label to find: a `double` for number labels, `std::string_view` (or a string literal) for text. |

## Returns

A `Shelf` of positions, named `pos`.

## Errors

Raises `pluss::Error` when the label is not found, and when the atlas was declared without a value.

## Practical Examples

### Example 1

A text label.

<!-- example: table/reference/atlas_label/pos_1.cpp -->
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
  std::cout << data.label().pos("tue") << "\n";
  return 0;
}
```

Output

```text
0  1
Name: pos, ptype: Series
```
<!-- /example -->

### Example 2

A number label.

<!-- example: table/reference/atlas_label/pos_2.cpp -->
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
  std::cout << data.label().pos(20.0) << "\n";
  return 0;
}
```

Output

```text
0  1
Name: pos, ptype: Series
```
<!-- /example -->

### Example 3

A label that repeats gives every position.

<!-- example: table/reference/atlas_label/pos_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_note({"a", "b", "a"})));
  std::cout << data.label().pos("a") << "\n";
  return 0;
}
```

Output

```text
0  0
1  2
Name: pos, ptype: Series
```
<!-- /example -->

### Example 4

An error: the label is not there.

<!-- example: table/reference/atlas_label/pos_4.cpp -->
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
  try {
    std::cout << data.label().pos("sun") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pos: Atlas::label().pos: label not found
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/pos_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().pos("mon") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pos: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pos: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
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
- [`slice`](slice.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="intersect.html">
    <span class="label">Previous</span>
    <span class="title">intersect</span>
  </a>
  <a class="next-link" href="range.html">
    <span class="label">Next</span>
    <span class="title">range</span>
  </a>
</div>
