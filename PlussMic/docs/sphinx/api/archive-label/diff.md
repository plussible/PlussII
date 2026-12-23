<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d944140c2f20 -->

# ArchiveLabelAccessor::diff

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::diff(const pluss::kindle::Stream& other) const
```

## What It Does

Gives the labels of the archive that are not in `other`. The archive's labels are those of [`values`](values.md): positions when none were set.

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

Labels only in the archive.

<!-- example: kindle/reference/archive_label/diff_1.cpp -->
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
  std::cout << data.label().diff(other) << "\n";
  return 0;
}
```

Output

```text
0  mon
1  wed
Name: diff, ptype: Note
```
<!-- /example -->

### Example 2

With number labels.

<!-- example: kindle/reference/archive_label/diff_2.cpp -->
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
  std::cout << data.label().diff(other) << "\n";
  return 0;
}
```

Output

```text
0  10
1  30
Name: diff, ptype: Series
```
<!-- /example -->

### Example 3

An archive without labels uses positions `0, 1, 2`.

<!-- example: kindle/reference/archive_label/diff_3.cpp -->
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
  std::cout << data.label().diff(other) << "\n";
  return 0;
}
```

Output

```text
0  0
Name: diff, ptype: Series
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/diff_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  try {
    std::cout << data.label().diff(Stream(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "diff: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
diff: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
  <a class="prev-link" href="align.html">
    <span class="label">Previous</span>
    <span class="title">align</span>
  </a>
  <a class="next-link" href="find.html">
    <span class="label">Next</span>
    <span class="title">find</span>
  </a>
</div>
