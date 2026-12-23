<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 67081e43c5c8 -->

# Archive::isabsent

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::isabsent(const pluss::kindle::TabelizePolicy& policy = {.align = Align::Outer}) const
```

## What It Does

Marks the entries a shorter key does not have, once the keys of each catalog are lined up. A missing value inside a key is not absent.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `TabelizePolicy`: how the keys line up; default `Outer`, which lines every key up to the longest. |

## Returns

An `Archive` of true and false over the lined-up entries.

## Errors

Raises `pluss::Error` when the archive was declared without a value. Raises when the policy is `Strict` and the keys differ in length.

## Practical Examples

### Example 1

Entries a shorter key does not have are true.

<!-- example: kindle/reference/archive/isabsent_1.cpp -->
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
  std::cout << data.isabsent() << "\n";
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

Equal lengths: nothing is absent.

<!-- example: kindle/reference/archive/isabsent_2.cpp -->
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
  std::cout << data.isabsent() << "\n";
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

A missing value is not absent.

<!-- example: kindle/reference/archive/isabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.isabsent() << "\n";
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

### Example 4

An explicit policy: the tail of the shorter key is lined up with the tail.

<!-- example: kindle/reference/archive/isabsent_4.cpp -->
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
  std::cout << data.isabsent(policy) << "\n";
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

An error: the policy `Strict` refuses keys of different lengths.

<!-- example: kindle/reference/archive/isabsent_5.cpp -->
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
  pluss::kindle::TabelizePolicy strict;
  strict.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.isabsent(strict) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isabsent: Archive::tabelize(strict): the keys have different record counts; pass a TabelizePolicy with align Inner, Outer, Left or Right
```
<!-- /example -->

### Example 6

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/isabsent_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.isabsent() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isabsent: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`fillabsent`](fillabsent.md): fill the absent entries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>
