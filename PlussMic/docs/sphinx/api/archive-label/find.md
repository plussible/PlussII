<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 911079d1a7a6 -->

# ArchiveLabelAccessor::find

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::ArchiveLabelAccessor::find(const pluss::kindle::Stream& targets) const
```

## What It Does

Looks up where each target label sits among the archive's labels. The result has one position for each target; a target that is not a label gives -1.

## Parameters

| Parameter | Meaning |
|---|---|
| `targets` | The labels to look up, a `Stream`. |

## Returns

A `Stream` of positions, named `find`, one for each target.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Find the position of several labels.

<!-- example: kindle/reference/archive_label/find_1.cpp -->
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
  std::cout << data.label().find(Stream(pluss::make_note({"wed", "mon"}))) << "\n";
  return 0;
}
```

Output

```text
0  2
1  0
Name: find, ptype: Series
```
<!-- /example -->

### Example 2

A label that is not there gives -1.

<!-- example: kindle/reference/archive_label/find_2.cpp -->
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
  std::cout << data.label().find(Stream(pluss::make_note({"sun", "tue"}))) << "\n";
  return 0;
}
```

Output

```text
0  -1
1  1
Name: find, ptype: Series
```
<!-- /example -->

### Example 3

Number labels.

<!-- example: kindle/reference/archive_label/find_3.cpp -->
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
  std::cout << data.label().find(Stream(pluss::make_series({30.0, 10.0}))) << "\n";
  return 0;
}
```

Output

```text
0  2
1  0
Name: find, ptype: Series
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/find_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  try {
    std::cout << data.label().find(Stream(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "find: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
find: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
- [`pos`](pos.md): a neighbour
- [`slice`](slice.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>
