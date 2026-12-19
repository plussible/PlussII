<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 63e705043173 -->

# Catalog::has

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::has(double value) const
pluss::kindle::Catalog pluss::kindle::Catalog::has(std::string_view value) const
pluss::kindle::Catalog pluss::kindle::Catalog::has(const char* value) const  has(std::string_view{value != nullptr ? value : ""}); } pluss::kindle::Catalog has(const pluss::kindle::Stream& values) const
```

## What It Does

Tests every value against one value or against a set of values and gives true or false, key by key. To test whether a key exists, use `contains`.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | A number or text to match. |
| `values` | A stream of values; a cell is true when it equals any of them. |

## Returns

A new `Catalog` of true and false with the same keys.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

True where a value equals a number, in every key.

<!-- example: kindle/reference/catalog/has_1.cpp -->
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
  std::cout << data.has(3.0) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, false, false, false]                      
visits                   | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 2

True where a text value matches.

<!-- example: kindle/reference/catalog/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.has("Tema") << "\n";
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
city                     | Series       | Series[bool]     | 4       | [false, true, false, false]                      
score                    | Series       | Series[bool]     | 4       | [false, false, false, false]                     
========================================================================================================================
```
<!-- /example -->

### Example 3

True where a value is one of several, given as a stream.

<!-- example: kindle/reference/catalog/has_3.cpp -->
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
  std::cout << data.has(Stream(pluss::make_series({3.0, 20.0}))) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, false, false, false]                      
visits                   | Series       | Series[bool]     | 4       | [false, true, false, false]                      
========================================================================================================================
```
<!-- /example -->

### Example 4

A number matches nothing in a text key.

<!-- example: kindle/reference/catalog/has_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.has(3.0) << "\n";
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
city                     | Series       | Series[bool]     | 4       | [false, false, false, false]                     
score                    | Series       | Series[bool]     | 4       | [true, false, false, false]                      
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/has_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.has(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`contains`](contains.md): whether a key exists
- [`eq`](eq.md): the same test for one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>
