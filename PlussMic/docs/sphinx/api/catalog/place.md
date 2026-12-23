<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9aa40f6d870d -->

# Catalog::place

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::place(std::string key, const pluss::kindle::Stream& value, std::string_view anchor_key, bool after = false) const
pluss::kindle::Catalog pluss::kindle::Catalog::place(std::string_view key, std::string_view anchor_key, bool after = false) const
```

## What It Does

Puts a key next to another key: a new one given with a stream, or an existing one moved.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to add or move. |
| `value` | The stream to store when adding a new key. |
| `anchor_key` | The existing key to sit next to. |
| `after` | False (default) puts the key before the anchor; true after it. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A new key placed after a named key.

<!-- example: kindle/reference/catalog/place_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("new", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "score", true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, new, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
new                      | Series       | Series[float64]  | 4       | [1, 1, 1, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Before it, the default.

<!-- example: kindle/reference/catalog/place_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("new", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [new, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
new                      | Series       | Series[float64]  | 4       | [1, 1, 1, 1]                                     
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

Move an existing key.

<!-- example: kindle/reference/catalog/place_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.place("visits", "score") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [visits, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

Move an existing key after another.

<!-- example: kindle/reference/catalog/place_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
      {"b", Stream(pluss::make_series({3.0, 4.0}))},
      {"c", Stream(pluss::make_series({5.0, 6.0}))},
  });
  std::cout << data.place("a", "c", true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [b, c, a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
b                        | Series       | Series[float64]  | 2       | [3, 4]                                           
c                        | Series       | Series[float64]  | 2       | [5, 6]                                           
a                        | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the anchor must be a key.

<!-- example: kindle/reference/catalog/place_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.place("new", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0})), "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
place: Catalog::place: unknown anchor key 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/place_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.place("a", "b") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "place: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
place: Catalog::place: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`insert`](insert.md): add at a position
- [`reorder`](reorder.md): set the whole order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot_table.html">
    <span class="label">Previous</span>
    <span class="title">pivot_table</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>
