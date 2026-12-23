<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a83a94040d3a -->

# Catalog::insert

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::insert(std::int64_t key_index, std::string key, const pluss::kindle::Stream& value) const
```

## What It Does

Adds a new key at a chosen position among the keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `key_index` | Where the key goes, counted from 0; the number of keys, or more, puts it last. |
| `key` | The new name; it must not already be a key. |
| `value` | The stream to store. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Add a key at position 1.

<!-- example: kindle/reference/catalog/insert_1.cpp -->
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
  std::cout << data.insert(1, "mid", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, mid, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
mid                      | Series       | Series[float64]  | 4       | [0, 0, 0, 0]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

Position 0 puts it first.

<!-- example: kindle/reference/catalog/insert_2.cpp -->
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
  std::cout << data.insert(0, "first", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [first, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
first                    | Series       | Series[float64]  | 4       | [0, 0, 0, 0]                                     
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A position equal to the number of keys, or past it, puts the key last.

<!-- example: kindle/reference/catalog/insert_3.cpp -->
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
  std::cout << data.insert(9, "last", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, last]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 1]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
last                     | Series       | Series[float64]  | 4       | [0, 0, 0, 0]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the name must be new.

<!-- example: kindle/reference/catalog/insert_4.cpp -->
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
    std::cout << data.insert(0, "score", Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
insert: Catalog::insert: duplicate key 'score'. Each name may appear only once: rename one of them, or drop the extra one.
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/insert_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const Catalog data;
  try {
    std::cout << data.insert(0, "x", Stream(pluss::make_series({0.0}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "insert: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
insert: Catalog::insert: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`place`](place.md): add next to a named key
- [`assign`](assign.md): add at the end

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info_string.html">
    <span class="label">Previous</span>
    <span class="title">info_string</span>
  </a>
  <a class="next-link" href="interp.html">
    <span class="label">Next</span>
    <span class="title">interp</span>
  </a>
</div>
