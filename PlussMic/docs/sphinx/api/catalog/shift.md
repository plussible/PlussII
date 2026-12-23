<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3e1e940ecac7 -->

# Catalog::shift

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::shift(std::int64_t periods = 1) const
```

## What It Does

Moves the entries of every key by a number of places within that key. The places left empty are missing, and each key keeps its length.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How many places to move; positive moves down, negative up. Default 1. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Move every key down by one row.

<!-- example: kindle/reference/catalog/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.shift() << "\n";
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
score                    | Series       | Series[float64]  | 5       | [NULL, 3, 1, ..., 1]                             
visits                   | Series       | Series[float64]  | 5       | [NULL, 10, 20, ..., 40]                          
========================================================================================================================
```
<!-- /example -->

### Example 2

Move up by passing a negative number.

<!-- example: kindle/reference/catalog/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.shift(-1) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [1, 4, 1, ..., NULL]                             
visits                   | Series       | Series[float64]  | 5       | [20, 30, 40, ..., NULL]                          
========================================================================================================================
```
<!-- /example -->

### Example 3

Each key keeps its own length, so a ragged catalog stays ragged.

<!-- example: kindle/reference/catalog/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.shift(1) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [NULL, 3, 1, ..., 1]                             
visits                   | Series       | Series[float64]  | 3       | [NULL, 10, 20]                                   
========================================================================================================================
```
<!-- /example -->

### Example 4

Move further than the length: everything is missing.

<!-- example: kindle/reference/catalog/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.shift(9) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [NULL, NULL, NULL, ..., NULL]                    
visits                   | Series       | Series[float64]  | 5       | [NULL, NULL, NULL, ..., NULL]                    
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/shift_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.shift() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`rank`](rank.md): replace values by places
- [`flow`](flow.md): chain your own step

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="show.html">
    <span class="label">Next</span>
    <span class="title">show</span>
  </a>
</div>
