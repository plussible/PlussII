<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 45f3fb1a1c0e -->

# ArchiveLabelAccessor::intersect

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::intersect(const pluss::kindle::Stream& other) const
```

## What It Does

Gives the labels that are in both the archive's labels and `other`. The archive's labels are those of [`values`](values.md): positions when none were set.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The other set of labels, a `Stream`. |

## Returns

A `Stream` of labels.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Labels in both.

<!-- example: kindle/reference/archive_label/intersect_1.cpp -->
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
  const auto other = Stream(pluss::make_note({"tue", "thu"}));
  std::cout << data.label().intersect(other) << "\n";
  return 0;
}
```

Output

```text
0  tue
Name: intersect, ptype: Note
```
<!-- /example -->

### Example 2

With number labels.

<!-- example: kindle/reference/archive_label/intersect_2.cpp -->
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
  const auto other = Stream(pluss::make_series({20.0, 40.0}));
  std::cout << data.label().intersect(other) << "\n";
  return 0;
}
```

Output

```text
0  20
Name: intersect, ptype: Series
```
<!-- /example -->

### Example 3

An archive without labels uses positions `0, 1, 2`.

<!-- example: kindle/reference/archive_label/intersect_3.cpp -->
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
  });
  const auto other = Stream(pluss::make_series({1.0, 5.0}));
  std::cout << data.label().intersect(other) << "\n";
  return 0;
}
```

Output

```text
0  1
Name: intersect, ptype: Series
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/intersect_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  try {
    std::cout << data.label().intersect(Stream(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "intersect: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
intersect: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
  <a class="prev-link" href="has.html">
    <span class="label">Previous</span>
    <span class="title">has</span>
  </a>
  <a class="next-link" href="pos.html">
    <span class="label">Next</span>
    <span class="title">pos</span>
  </a>
</div>
