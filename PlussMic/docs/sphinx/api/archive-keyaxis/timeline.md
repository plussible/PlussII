<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aff8aa010920 -->

# ArchiveKeyAxisAccessor::timeline

[Back to ArchiveKeyAxisAccessor API Reference](../../archive_keyaxis_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveKeyAxisAccessor::timeline() const
```

## What It Does

Keeps the keys that hold points in time, in every catalog.

## Parameters

None.

## Returns

An `Archive` with the timeline keys only.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Keep the time key.

<!-- example: kindle/reference/archive_keyaxis/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}, {"score", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().timeline() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Archive
------------------------------------------------------------------------------------------------------------------------
fact            | value
------------------------------------------------------------------------------------------------------------------------
depth           | 1 catalogs
keys            | 1 each
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Timeline × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

No time keys: none stay.

<!-- example: kindle/reference/archive_keyaxis/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.keyaxis().timeline().catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A duration is not a point in time.

<!-- example: kindle/reference/archive_keyaxis/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"took", Stream(pluss::duration::seconds(std::vector<std::int64_t>{30}))}, {"score", Stream(pluss::make_series({1.0}))}}),
  });
  std::cout << data.keyaxis().timeline().catalog(0).nkeys() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_keyaxis/timeline_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.keyaxis().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="suffix.html">
    <span class="label">Previous</span>
    <span class="title">suffix</span>
  </a>
</div>
