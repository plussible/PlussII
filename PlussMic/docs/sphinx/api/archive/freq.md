<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8ca53393cd70 -->

# Archive::freq

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::freq(pluss::kindle::FreqOptions options = {}) const
```

## What It Does

Counts how often each value of each key occurs, most common first, in every catalog on its own.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `FreqOptions`; its fields are listed below. |

### FreqOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `top` | `std::int64_t` | `0` | Keep only this many of the most common values per key; 0 keeps all. |
| `dropnull` | `bool` | `true` | True leaves missing values out of the count; false counts them as a value. |

## Returns

An `Archive` of the same depth holding the values and their counts.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Count every value.

<!-- example: kindle/reference/archive/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Catalog({{"city", Stream(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Stream(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  std::cout << data.freq() << "\n";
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
keys            | 2 each
entries per key | 2 to 3 (10 in all)
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep only the most common value of each key with `top`.

<!-- example: kindle/reference/archive/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Ho"}))}, {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 1.0, 3.0}))}}),
      Catalog({{"city", Stream(pluss::make_note({"Wa", "Wa", "Ho"}))}, {"score", Stream(pluss::make_series({5.0, 5.0, 6.0}))}}),
  });
  pluss::kindle::FreqOptions options;
  options.top = 1;
  std::cout << data.freq(options) << "\n";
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
keys            | 2 each
entries per key | 1 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Missing values are left out of the count by default.

<!-- example: kindle/reference/archive/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  std::cout << data.freq() << "\n";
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

With `dropnull` false they are counted as a value.

<!-- example: kindle/reference/archive/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 9.0, 9.0}), pluss::make_series({true, true, true, false, false}))}}),
  });
  pluss::kindle::FreqOptions options;
  options.dropnull = false;
  std::cout << data.freq(options) << "\n";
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
ptypes          | Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/freq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.freq() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): the distinct values
- [`ndistinct`](ndistinct.md): how many there are

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="flow.html">
    <span class="label">Previous</span>
    <span class="title">flow</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>
