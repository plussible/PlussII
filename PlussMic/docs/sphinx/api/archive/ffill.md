<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dfe4206f3881 -->

# Archive::ffill

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::ffill() const
```

## What It Does

Fills each missing value with the last present value before it, key by key and catalog by catalog. A missing value with nothing before it stays missing.

## Parameters

None.

## Returns

An `Archive` of the same depth and keys.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

A gap is filled from the left; a leading gap has nothing to copy and stays.

<!-- example: kindle/reference/archive/ffill_1.cpp -->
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
  std::cout << data.ffill() << "\n";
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

Each catalog fills on its own: a gap is never filled from another date.

<!-- example: kindle/reference/archive/ffill_2.cpp -->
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
  std::cout << data.ffill().catalog(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [1, 1, 1, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Nothing missing, nothing changes.

<!-- example: kindle/reference/archive/ffill_3.cpp -->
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
  std::cout << data.ffill() << "\n";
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

### Example 4

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/ffill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.ffill() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ffill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ffill: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`bfill`](bfill.md): fill from the right
- [`fillnull`](fillnull.md): fill with a value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="fillabsent.html">
    <span class="label">Next</span>
    <span class="title">fillabsent</span>
  </a>
</div>
