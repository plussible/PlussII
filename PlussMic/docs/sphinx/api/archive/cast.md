<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 664189146bdd -->

# Archive::cast

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::ArchiveCastAccessor pluss::kindle::Archive::cast() const
pluss::kindle::ArchiveCastAccessor pluss::kindle::Archive::cast(const pluss::table::ShelfCastOptions& options) const
pluss::kindle::Archive pluss::kindle::Archive::cast(pluss::table::ShelfCastTarget target, const pluss::table::ShelfCastOptions& options = {}) const
```

## What It Does

Reads the values of every catalog as another kind: numbers, text, timeline or duration. Without a target it returns an accessor that is told the target by a method (`series()`, `note()`, `timeline()`, `duration()`); with a target it converts at once. `ShelfCastOptions` says what to do with a value that cannot be read.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `pluss::table::ShelfCastOptions`: `series_dtype` (the number type to read into), `format` (the text pattern for time) and `invalid` (`Raise`, the default, or `Null` to make an unreadable date or duration missing; text that is not a number is always made missing). |
| `target` | `Series`, `Note`, `Timeline` or `Duration`: the kind to convert every key to. |

## Returns

An [`ArchiveCastAccessor`](../../archive_cast_accessor_api_reference) for the first two forms, an `Archive` for the form that gives a target.

## Errors

Raises `pluss::Error` when a date or a duration cannot be read and `invalid` is `Raise`, and when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Accessor form
- Target form
- Options with each form
- `ParseInvalid::Null`
- A target other than Series
- Unreadable text
- Undefined archive

### Example 1

Read text as numbers, through the accessor.

<!-- example: kindle/reference/archive/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"1", "2.5"}))}}),
      Catalog({{"a", Stream(pluss::make_note({"4", "8"}))}}),
  });
  std::cout << data.cast().series() << "\n";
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
depth           | 2 catalogs
keys            | 1 each
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Give the target at once.

<!-- example: kindle/reference/archive/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"v", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.cast(pluss::table::ShelfCastTarget::Note) << "\n";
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
ptypes          | Note × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Unreadable text becomes missing; it never raises.

<!-- example: kindle/reference/archive/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"1", "pear"}))}}),
  });
  std::cout << data.cast().series() << "\n";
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
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

Options with a target: the number type.

<!-- example: kindle/reference/archive/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"a", Stream(pluss::make_note({"1", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Float32;
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, options).catalog(0).dtypes() << "\n";
  return 0;
}
```

Output

```text
a  Series<float32>
ptype: Note
```
<!-- /example -->

### Example 5

Whole numbers read as nanosecond durations.

<!-- example: kindle/reference/archive/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"ns", Stream(pluss::make_series(std::vector<std::int64_t>{1000000000, 5000000000}))}}),
  });
  std::cout << data.cast(pluss::table::ShelfCastTarget::Duration) << "\n";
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

### Example 6

An error: text that is not a date, with the default `Raise`.

<!-- example: kindle/reference/archive/cast_6.cpp -->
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
    std::cout << data.cast(pluss::table::ShelfCastTarget::Timeline) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Archive::cast: moment: failed to parse datetime
```
<!-- /example -->

### Example 7

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/cast_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.cast(pluss::table::ShelfCastTarget::Note) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`astype`](astype.md): change the number type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="catalog.html">
    <span class="label">Next</span>
    <span class="title">catalog</span>
  </a>
</div>
