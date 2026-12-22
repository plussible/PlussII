<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 82544779068b -->

# Archive::fillnull

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::fillnull(double value) const
template <std::integral T> pluss::kindle::Archive pluss::kindle::Archive::fillnull(T value) const
pluss::kindle::Archive pluss::kindle::Archive::fillnull(const pluss::mic::FillValue& value) const
pluss::kindle::Archive pluss::kindle::Archive::fillnull(std::string_view value) const
pluss::kindle::Archive pluss::kindle::Archive::fillnull(const char* value) const
pluss::kindle::Archive pluss::kindle::Archive::fillnull(const pluss::Timeline& value) const
pluss::kindle::Archive pluss::kindle::Archive::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value with a value, in each key that can hold it: a number goes into numeric keys, text into text keys, a timeline value into time keys and a duration into duration keys. NaN and infinity are values, not missing cells, and are left alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number (`double` or any integer), `std::string_view` or a string literal, `pluss::Timeline`, `pluss::Duration`, or a `pluss::mic::FillValue` holding one of them. A key of another type is left as it is. |

## Returns

An `Archive` of the same depth and keys with the gaps filled.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- `double`
- integer
- `FillValue`
- `std::string_view`
- string literal
- `pluss::Timeline`
- `pluss::Duration`
- undefined archive

### Example 1

A number (`double`) fills the numeric keys.

<!-- example: kindle/reference/archive/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Catalog({{"score", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(0.5) << "\n";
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
entries per key | 4 to 5 (9 in all)
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

A whole number fills them too.

<!-- example: kindle/reference/archive/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Catalog({{"score", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(0) << "\n";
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
entries per key | 4 to 5 (9 in all)
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

A `pluss::mic::FillValue` holding a number.

<!-- example: kindle/reference/archive/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Catalog({{"score", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)) << "\n";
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
entries per key | 4 to 5 (9 in all)
key names       | the same in every catalog
ptypes          | Series × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

Text (`std::string_view`) fills the text keys and leaves the numbers as they are.

<!-- example: kindle/reference/archive/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(std::string_view("unknown")) << "\n";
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
keys            | 2 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Note × 1, Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 5

A string literal reads as text.

<!-- example: kindle/reference/archive/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Stream(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull("unknown") << "\n";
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
keys            | 2 each
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Note × 1, Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 6

A `pluss::Timeline` fills the time keys.

<!-- example: kindle/reference/archive/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"when", Stream(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Timeline × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 7

A `pluss::Duration` fills the duration keys.

<!-- example: kindle/reference/archive/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"took", Stream(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Duration × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.fillnull(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): copy the value before
- [`bfill`](bfill.md): copy the value after
- [`dropnull`](dropnull.md): remove the records with gaps
- [`isnull`](isnull.md): mark the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
