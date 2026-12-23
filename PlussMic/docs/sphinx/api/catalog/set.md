<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f4cb0f5ae6b1 -->

# Catalog::set

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog::LetSlot pluss::kindle::Catalog::set(std::string_view key)
pluss::kindle::Catalog::LetSlots pluss::kindle::Catalog::set(pluss::msharp::RangeView::Of<std::string_view> keys)
pluss::kindle::Catalog::LetSlots pluss::kindle::Catalog::set(std::initializer_list<std::string_view> keys)
```

## What It Does

Stores streams under keys in place, with assignment: `catalog.set("x") = stream`. An existing key is replaced and a new one is added at the end. Use `assign` for the form that gives a new catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to write. |
| `keys` | Several keys, assigned from a list of streams in the same order. |

## Returns

An assignment target; assign a `Stream`, a one-key `Catalog`, or for several keys a list of streams.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Store a stream under a new key; the catalog changes in place.

<!-- example: kindle/reference/catalog/set_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("double") = data.keys("score") * 2.0;
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, double]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
double                   | Series       | Series[float64]  | 4       | [6, 2, 8, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

An existing key is replaced.

<!-- example: kindle/reference/catalog/set_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("score") = Stream(pluss::make_series({0.0, 0.0, 0.0, 0.0}));
  std::cout << data << "\n";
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
score                    | Series       | Series[float64]  | 4       | [0, 0, 0, 0]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

Keys keep their own lengths; nothing is padded.

<!-- example: kindle/reference/catalog/set_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("short") = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [score, visits, short]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
short                    | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

Several keys at once from a list of streams.

<!-- example: kindle/reference/catalog/set_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set({"a", "b"}) = {Stream(pluss::make_series({1.0, 2.0})), Stream(pluss::make_series({3.0, 4.0}))};
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [score, visits, a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
a                        | Series       | Series[float64]  | 2       | [1, 2]                                           
b                        | Series       | Series[float64]  | 2       | [3, 4]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

A catalog with one key can be stored the same way.

<!-- example: kindle/reference/catalog/set_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.set("score") = data.keys({"visits"});
  std::cout << data << "\n";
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
score                    | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/set_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  Catalog data;
  try {
    data.set("x") = Stream(pluss::make_series({1.0}));
  } catch (const pluss::Error& e) {
    std::cout << "set: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
set: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`assign`](assign.md): the same on a copy
- [`put`](put.md): write where a mask is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="select.html">
    <span class="label">Previous</span>
    <span class="title">select</span>
  </a>
  <a class="next-link" href="shape.html">
    <span class="label">Next</span>
    <span class="title">shape</span>
  </a>
</div>
