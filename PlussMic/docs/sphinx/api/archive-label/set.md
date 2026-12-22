<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eaa991f9087e -->

# ArchiveLabelAccessor::set

[Back to ArchiveLabelAccessor API Reference](../../archive_label_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveLabelAccessor::set(const pluss::kindle::Stream& labels) const
```

## What It Does

Attaches depth labels, one for each catalog, and returns the labelled archive. Existing labels are replaced. The labels can be text, numbers or timeline values.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | A `Stream` with one value for each catalog. |

## Returns

An `Archive` with the labels set; the catalogs are shared, not copied.

## Errors

Raises `pluss::Error` when the count of labels differs from the depth, and when the archive was declared without a value.

## Practical Examples

### Example 1

Text labels.

<!-- example: kindle/reference/archive_label/set_1.cpp -->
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
  std::cout << data.label().set(Stream(pluss::make_note({"mon", "tue"}))).label().values() << "\n";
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

<!-- example: kindle/reference/archive_label/set_2.cpp -->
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
  std::cout << data.label().set(Stream(pluss::make_series({2024.0, 2025.0}))).label().values() << "\n";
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

<!-- example: kindle/reference/archive_label/set_3.cpp -->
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
  std::cout << data.label().set(Stream(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-02-01T00:00:00Z"}))).label().values() << "\n";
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

<!-- example: kindle/reference/archive_label/set_4.cpp -->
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
  std::cout << data.label().set(Stream(pluss::make_note({"a", "b", "c"}))).label().values() << "\n";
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

An error: one label for each catalog is needed.

<!-- example: kindle/reference/archive_label/set_5.cpp -->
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
  try {
    std::cout << data.label().set(Stream(pluss::make_note({"mon"}))).label().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Archive: depth labels length must match catalog depth
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_label/set_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Stream;

int main() {
  const Archive data;
  try {
    std::cout << data.label().set(Stream(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Archive::label: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
