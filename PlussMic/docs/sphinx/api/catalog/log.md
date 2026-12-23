<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cca7d7a84f3e -->

# Catalog::log

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::log() const
```

## What It Does

The natural logarithm of every number. Keys that are not numbers are kept as they are.

## Parameters

None.

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The natural logarithm of every number.

<!-- example: kindle/reference/catalog/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 4       | [0, 1, 2.30258509299, 4.60517018599]             
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value stays missing.

<!-- example: kindle/reference/catalog/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 3       | [0, NULL, 2.30258509299]                         
========================================================================================================================
```
<!-- /example -->

### Example 3

Every key is worked on.

<!-- example: kindle/reference/catalog/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Stream(pluss::make_series({100.0, 10.0, 2.718281828459045, 1.0}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 4       | [0, 1, 2.30258509299, 4.60517018599]             
b                        | Series       | Series[float64]  | 4       | [4.60517018599, 2.30258509299, 1, 0]             
========================================================================================================================
```
<!-- /example -->

### Example 4

A ragged catalog keeps each key's length.

<!-- example: kindle/reference/catalog/log_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.718281828459045, 10.0, 100.0}))},
      {"b", Stream(pluss::make_series({1.0, 2.718281828459045}))},
  });
  std::cout << data.log() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 4       | [0, 1, 2.30258509299, 4.60517018599]             
b                        | Series       | Series[float64]  | 2       | [0, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/log_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.log() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`round`](round.md): round to decimals
- [`clip`](clip.md): limit the range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_txt.html">
    <span class="label">Previous</span>
    <span class="title">load_txt</span>
  </a>
  <a class="next-link" href="lor.html">
    <span class="label">Next</span>
    <span class="title">lor</span>
  </a>
</div>
