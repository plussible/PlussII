<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aff8aa010920 -->

# ArchiveCastAccessor::timeline

[Back to ArchiveCastAccessor API Reference](../../archive_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveCastAccessor::timeline() const
```

## What It Does

Reads the values of every key as points in time. Text is parsed as dates; the `format` option names the pattern.

## Parameters

None.

## Returns

An `Archive` of timeline keys.

## Errors

Raises `pluss::Error` when a value cannot be read and `invalid` is `Raise`, and when the archive was declared without a value.

## Practical Examples

### Example 1

ISO text as times.

<!-- example: kindle/reference/archive_cast/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"2024-01-31T09:15:30Z", "2024-02-29T00:00:00Z"}))}}),
  });
  std::cout << data.cast().timeline() << "\n";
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
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Timeline × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Unreadable text becomes missing with `invalid = Null`.

<!-- example: kindle/reference/archive_cast/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"2024-01-31T09:15:30Z", "soon"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).timeline() << "\n";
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
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Timeline × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

A `format` for text that is not ISO.

<!-- example: kindle/reference/archive_cast/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"31/01/2024"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline() << "\n";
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

### Example 4

An error: unreadable text with the default `Raise`.

<!-- example: kindle/reference/archive_cast/timeline_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"d", Stream(pluss::make_note({"soon"}))}}),
  });
  try {
    std::cout << data.cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Archive::cast(Timeline): moment: failed to parse datetime
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_cast/timeline_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.cast().timeline() << "\n";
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

- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="series.html">
    <span class="label">Previous</span>
    <span class="title">series</span>
  </a>
</div>
