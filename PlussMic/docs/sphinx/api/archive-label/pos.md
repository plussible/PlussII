<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 735881134de7 -->

# ArchiveLabelAccessor::pos

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::pos(double value) const
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::pos(std::string_view value) const
```

## What It Does

Gives the positions of one label: a number, or text. A label that appears more than once gives every position; one that does not appear raises.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The label to find: a `double` for number labels, `std::string_view` (or a string literal) for text. |

## Returns

A `Stream` of positions, named `pos`.

## Errors

Raises `pluss::Error` when the label is not found, and when the archive was declared without a value.

## Practical Examples

### Example 1

A text label.

<!-- example: kindle/reference/archive_label/pos_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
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

<!-- example: kindle/reference/archive_label/pos_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0}))}}),
  },
      Stream(pluss::make_series({10.0, 20.0, 30.0})));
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

<!-- example: kindle/reference/archive_label/pos_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({3.0}))}}),
  },
      Stream(pluss::make_note({"a", "b", "a"})));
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

<!-- example: kindle/reference/archive_label/pos_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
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
pos: Archive::label().pos: label not found
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/pos_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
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
pos: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
