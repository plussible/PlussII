<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: af0af5736b55 -->

# Archive::fillabsent

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::fillabsent(const pluss::mic::FillValue& value, const pluss::kindle::TabelizePolicy& policy = {.align = Align::Outer}) const
```

## What It Does

Fills the entries a shorter key does not have, so every key of a catalog reaches the same length. An absent entry is not a missing value: it is past the end of the key.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into an absent entry: a number, text or other `pluss::mic::FillValue`. |
| `policy` | A `TabelizePolicy`: how the keys line up first; `align` must keep every entry (`Outer`, the default) and the other fields are read as in `tabelize`. |

## Returns

An `Archive` with equal-length keys in every catalog.

## Errors

Raises `pluss::Error` when the archive was declared without a value. Raises when the policy drops entries (`Inner`).

## Practical Examples

### Example 1

A shorter key is padded to the longest with a value.

<!-- example: kindle/reference/archive/fillabsent_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
  });
  std::cout << data.fillabsent(pluss::mic::FillValue(0.0)) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

Equal lengths: nothing to fill.

<!-- example: kindle/reference/archive/fillabsent_2.cpp -->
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
  std::cout << data.fillabsent(pluss::mic::FillValue(0.0)) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 3

Text fills a text key.

<!-- example: kindle/reference/archive/fillabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema", "Ho"}))}, {"tag", Stream(pluss::make_note({"a"}))}}),
  });
  std::cout << data.fillabsent(pluss::mic::FillValue("n/a")) << "\n";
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
ptypes          | Note × 2
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 4

Aligned from the tail: the front is padded.

<!-- example: kindle/reference/archive/fillabsent_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  policy.align_by = pluss::kindle::AlignBy::Pos;
  std::cout << data.fillabsent(pluss::mic::FillValue(9.0), policy) << "\n";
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
entries per key | 3 each
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: `Inner` drops entries instead of keeping them, so filling is refused.

<!-- example: kindle/reference/archive/fillabsent_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0}))}}),
  });
  pluss::kindle::TabelizePolicy inner;
  inner.align = pluss::kindle::Align::Inner;
  try {
    std::cout << data.fillabsent(pluss::mic::FillValue(0.0), inner) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Archive::fillabsent: outer alignment is required to retain all entries
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/fillabsent_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.fillabsent(pluss::mic::FillValue(0.0)) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isabsent`](isabsent.md): mark the absent entries
- [`fillnull`](fillnull.md): fill the missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>
