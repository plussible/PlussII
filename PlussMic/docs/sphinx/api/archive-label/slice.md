<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a4b5395bc751 -->

# ArchiveLabelAccessor::slice

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::slice(std::string_view start, std::string_view stop) const
```

## What It Does

Gives the labels from `start` to `stop`, both included, taken in the order the labels have. It is a range of labels, where [`Archive::slice_depth`](../archive/slice_depth.md) is a range of positions.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first label of the range. |
| `stop` | The last label of the range (included). |

## Returns

A `Stream` of the labels in the range, named `slice`.

## Errors

Raises `pluss::Error` when a label is not found, when the start comes after the stop, and when the archive was declared without a value.

## Practical Examples

### Example 1

From one label to another.

<!-- example: kindle/reference/archive_label/slice_1.cpp -->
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
  std::cout << data.label().slice("mon", "tue") << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
Name: slice, ptype: Note
```
<!-- /example -->

### Example 2

A single label, when start and stop agree.

<!-- example: kindle/reference/archive_label/slice_2.cpp -->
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
  std::cout << data.label().slice("wed", "wed") << "\n";
  return 0;
}
```

Output

```text
0  wed
Name: slice, ptype: Note
```
<!-- /example -->

### Example 3

The whole range.

<!-- example: kindle/reference/archive_label/slice_3.cpp -->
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
  std::cout << data.label().slice("mon", "wed") << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
Name: slice, ptype: Note
```
<!-- /example -->

### Example 4

An error: the start comes after the stop.

<!-- example: kindle/reference/archive_label/slice_4.cpp -->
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
    std::cout << data.label().slice("wed", "mon") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice: Archive::label().slice: start label occurs after stop label
```
<!-- /example -->

### Example 5

An error: a label that is not there.

<!-- example: kindle/reference/archive_label/slice_5.cpp -->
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
    std::cout << data.label().slice("mon", "sun") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice: Archive::label().slice: stop label not found
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/slice_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.label().slice("mon", "tue") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "slice: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
slice: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="set.html">
    <span class="label">Previous</span>
    <span class="title">set</span>
  </a>
  <a class="next-link" href="sort.html">
    <span class="label">Next</span>
    <span class="title">sort</span>
  </a>
</div>
