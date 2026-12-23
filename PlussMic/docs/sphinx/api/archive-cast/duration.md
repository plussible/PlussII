<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c217bb8bba5f -->

# ArchiveCastAccessor::duration

[Back to ArchiveCastAccessor API Reference](../../archive_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::ArchiveCastAccessor::duration() const
```

## What It Does

Reads the values of every key as lengths of time. Numbers and text are both read as whole nanoseconds, so no unit is guessed; the options say what to do with a value that cannot be read.

## Parameters

None.

## Returns

An `Archive` of duration keys.

## Errors

Raises `pluss::Error` when a value cannot be read and `invalid` is `Raise`, and when the archive was declared without a value.

## Practical Examples

### Example 1

Whole numbers as nanoseconds.

<!-- example: kindle/reference/archive_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_series(std::vector<std::int64_t>{1000000000, 5}))}}),
  });
  std::cout << data.cast().duration() << "\n";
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
ptypes          | Duration × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Text holding whole nanoseconds.

<!-- example: kindle/reference/archive_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_note({"1000000000", "-5"}))}}),
  });
  std::cout << data.cast().duration() << "\n";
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
ptypes          | Duration × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Unreadable text becomes missing with `invalid = Null`.

<!-- example: kindle/reference/archive_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_note({"1500", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).duration() << "\n";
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
ptypes          | Duration × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: unreadable text with the default `Raise`.

<!-- example: kindle/reference/archive_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_note({"pear"}))}}),
  });
  try {
    std::cout << data.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Archive::cast(Duration): could not parse exact signed nanoseconds from 'pear'
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive_cast/duration_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
