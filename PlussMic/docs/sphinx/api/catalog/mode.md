<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d96b59f07c69 -->

# Catalog::mode

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::mode(bool drop_nulls = true) const
```

## What It Does

Finds the most frequent value of each key. A key may give several values when several are equally frequent.

## Parameters

| Parameter | Meaning |
|---|---|
| `drop_nulls` | True (default) ignores missing values; false counts them, so a missing value can be the mode. |

## Returns

A new `Catalog` with the modes of each key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The most frequent value of each key.

<!-- example: kindle/reference/catalog/mode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.mode() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 1       | [Accra]                                          
score                    | Series       | Series[float64]  | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 2

With a tie, every tied value is given.

<!-- example: kindle/reference/catalog/mode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.mode() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is ignored by default.

<!-- example: kindle/reference/catalog/mode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0, 9.0}), pluss::make_series({true, false, true, true, false}))},
  });
  std::cout << data.mode() << "\n";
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
x                        | Series       | Series[float64]  | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

With `drop_nulls` false, a missing value can be the most frequent one.

<!-- example: kindle/reference/catalog/mode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0, 9.0}), pluss::make_series({true, false, true, true, false}))},
  });
  std::cout << data.mode(false) << "\n";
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
x                        | Series       | Series[float64]  | 2       | [1, NULL]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

A ragged catalog keeps each key apart.

<!-- example: kindle/reference/catalog/mode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.mode() << "\n";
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
score                    | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
visits                   | Series       | Series[float64]  | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/mode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.mode() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mode: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tally`](tally.md): count every value
- [`median`](median.md): the middle value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mod.html">
    <span class="label">Previous</span>
    <span class="title">mod</span>
  </a>
  <a class="next-link" href="mul.html">
    <span class="label">Next</span>
    <span class="title">mul</span>
  </a>
</div>
