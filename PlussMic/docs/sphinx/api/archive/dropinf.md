<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d48864af64a -->

# Archive::dropinf

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::kindle::Archive::dropinf() const
```

## What It Does

Removes, from every catalog, the records where any key holds an infinity of either sign.

## Parameters

None.

## Returns

An `Archive` of the same depth; each catalog is shortened on its own.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

Remove the records that hold an infinity, in each date separately.

<!-- example: kindle/reference/archive/dropinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(), 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Stream(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.dropinf() << "\n";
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
entries per key | 3 to 5 (16 in all)
key names       | the same in every catalog
ptypes          | Series × 4
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 2

A date with nothing to remove is returned as it was.

<!-- example: kindle/reference/archive/dropinf_2.cpp -->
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
  std::cout << data.dropinf() << "\n";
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

The depth does not change, even when a date loses every record.

<!-- example: kindle/reference/archive/dropinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::quiet_NaN()}))}}),
  });
  std::cout << data.dropinf().depth() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

A key that is text never causes a drop.

<!-- example: kindle/reference/archive/dropinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}, {"score", Stream(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.dropinf() << "\n";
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
entries per key | 2 each
key names       | the same in every catalog
ptypes          | Note × 1, Series × 1
depth labels    | none
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/dropinf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.dropinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinf: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="drop.html">
    <span class="label">Previous</span>
    <span class="title">drop</span>
  </a>
  <a class="next-link" href="dropinvalid.html">
    <span class="label">Next</span>
    <span class="title">dropinvalid</span>
  </a>
</div>
