<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ecf634cdf6df -->

# Archive::dloc

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::dloc(std::int64_t i) const
```

## What It Does

Returns one catalog by its position, exactly as [`catalog`](catalog.md) does. The name pairs with [`loc`](loc.md): `dloc` is by position, `loc` is by label.

## Parameters

| Parameter | Meaning |
|---|---|
| `i` | The depth index; negative values count from the end. |

## Returns

A `Catalog`: the catalog at that depth.

## Errors

Raises `pluss::Error` when the position is outside the stack, and when the archive was declared without a value.

## Practical Examples

### Example 1

The first catalog by position.

<!-- example: kindle/reference/archive/dloc_1.cpp -->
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
  std::cout << data.dloc(0) << "\n";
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

### Example 2

A negative position counts from the end.

<!-- example: kindle/reference/archive/dloc_2.cpp -->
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
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.dloc(-1) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [5, 5, 9]                                        
visits                   | Series       | Series[float64]  | 3       | [70, 80, 90]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Position ignores the depth labels.

<!-- example: kindle/reference/archive/dloc_3.cpp -->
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
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.dloc(1) << "\n";
  std::cout << data.loc("tue") << "\n";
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
score                    | Series       | Series[float64]  | 3       | [2, 7, 1]                                        
visits                   | Series       | Series[float64]  | 3       | [40, 50, 60]                                     
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [2, 7, 1]                                        
visits                   | Series       | Series[float64]  | 3       | [40, 50, 60]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the position is outside the stack.

<!-- example: kindle/reference/archive/dloc_4.cpp -->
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
    std::cout << data.dloc(2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dloc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dloc: Archive: index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/dloc_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.dloc(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dloc: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dloc: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`catalog`](catalog.md): the same call
- [`loc`](loc.md): read by label

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="distinct.html">
    <span class="label">Previous</span>
    <span class="title">distinct</span>
  </a>
  <a class="next-link" href="drop.html">
    <span class="label">Next</span>
    <span class="title">drop</span>
  </a>
</div>
