<!-- pluss-hand-authored -->

# Locus::from_archive

[Back to Locus API Reference](../../locus_api_reference)

## Signature

```cpp
static pluss::bundle::Locus pluss::bundle::Locus::from_archive(const pluss::kindle::Archive& archive)
```

## What It Does

Builds a workspace from an `Archive`: one table for each depth slice, named by the depth label when the labels are text and by `catalog_0`, `catalog_1`, ... when they are not. The tables carry no links or metadata; declare them afterwards.

## Parameters

| Parameter | Meaning |
|---|---|
| `archive` | The `Archive` to read. |

## Returns

A `Locus` with one table for each catalog of the archive.

## Errors

Raises `pluss::Error` when the archive has no value (it was declared without one).

## Practical Examples

### Example 1

An archive with text depth labels.

<!-- example: bundle/reference/locus/from_archive_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  }, Stream(pluss::make_note({"mon", "tue"})));
  const auto data = Locus::from_archive(archive);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
mon
tue
```
<!-- /example -->

### Example 2

Without labels the tables get generated names.

<!-- example: bundle/reference/locus/from_archive_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto data = Locus::from_archive(archive);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
catalog_0
catalog_1
```
<!-- /example -->

### Example 3

Each table is the catalog of its slice.

<!-- example: bundle/reference/locus/from_archive_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"a", Stream(pluss::make_series({3.0, 4.0}))}}),
  }, Stream(pluss::make_note({"mon", "tue"})));
  const auto data = Locus::from_archive(archive);
  std::cout << data.catalog("tue").maxentries() << "\n";
  std::cout << data.nrelationships() << "\n";
  return 0;
}
```

Output

```text
2
0
```
<!-- /example -->

### Example 4

A ragged catalog stays ragged.

<!-- example: bundle/reference/locus/from_archive_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;
using pluss::kindle::Archive;

int main() {
  const auto archive = pluss::kindle::Archive({
      Catalog({{"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))}, {"b", Stream(pluss::make_series({4.0, 5.0}))}}),
  });
  const auto data = Locus::from_archive(archive);
  std::cout << data.catalog("catalog_0").maxentries() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 5

An error: an archive without a value.

<!-- example: bundle/reference/locus/from_archive_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Locus;
using pluss::kindle::Archive;

int main() {
  const pluss::kindle::Archive archive;
  try {
    const auto data = Locus::from_archive(archive);
    std::cout << data.ntables() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_archive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_archive: Locus::from_archive: undefined Archive
```
<!-- /example -->

## See Also

- [`inject`](inject.md): add the slices of an archive to a workspace
- [`from_nexus`](from_nexus.md): start from a `Nexus`

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from.html">
    <span class="label">Previous</span>
    <span class="title">from</span>
  </a>
  <a class="next-link" href="from_nexus.html">
    <span class="label">Next</span>
    <span class="title">from_nexus</span>
  </a>
</div>
