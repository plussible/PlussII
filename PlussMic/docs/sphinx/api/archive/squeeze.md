<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 43b0bad38b4c -->

# Archive::squeeze

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::squeeze() const
```

## What It Does

Turns an archive of exactly one catalog into that catalog. It is the way back from a stack of depth 1 to the flat form.

## Parameters

None.

## Returns

A `Catalog`: the only catalog of the archive.

## Errors

Raises `pluss::Error` when the depth is not 1, and when the archive was declared without a value.

## Practical Examples

### Example 1

A one-catalog archive becomes its catalog.

<!-- example: kindle/reference/archive/squeeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << data.squeeze() << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

A depth selection first, then the catalog.

<!-- example: kindle/reference/archive/squeeze_2.cpp -->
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
  std::cout << data.head(1).squeeze() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 20, 30]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

The result is the same catalog that `catalog(0)` gives.

<!-- example: kindle/reference/archive/squeeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().keys() == data.catalog(0).keys()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: more than one catalog.

<!-- example: kindle/reference/archive/squeeze_4.cpp -->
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
  try {
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Archive::squeeze requires depth == 1
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/squeeze_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`catalog`](catalog.md): a catalog by position
- [`head`](head.md): the first catalogs

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice_depth.html">
    <span class="label">Previous</span>
    <span class="title">slice_depth</span>
  </a>
  <a class="next-link" href="std_depth.html">
    <span class="label">Next</span>
    <span class="title">std_depth</span>
  </a>
</div>
