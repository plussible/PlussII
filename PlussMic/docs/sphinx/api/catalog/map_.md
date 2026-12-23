<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bc2cb3c8e9c -->

# Catalog::map_

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog& pluss::kindle::Catalog::map_(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn)
```

## What It Does

Applies a function to every key in place, like `map` but changing this catalog and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function from a `Stream` to a `Stream`, called once for each key. |

## Returns

A reference to this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Change the catalog in place.

<!-- example: kindle/reference/catalog/map__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.map_([](const pluss::kindle::Stream& s) { return s * 2.0; });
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
score                    | Series       | Series[float64]  | 4       | [6, 2, 8, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [20, 40, 60, 80]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the catalog, so it chains.

<!-- example: kindle/reference/catalog/map__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  data.map_([](const pluss::kindle::Stream& s) { return s + 1.0; }).map_([](const pluss::kindle::Stream& s) { return s * 2.0; });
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
score                    | Series       | Series[float64]  | 4       | [8, 4, 10, 4]                                    
visits                   | Series       | Series[float64]  | 4       | [22, 42, 62, 82]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/map__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  Catalog data;
  try {
    data.map_([](const pluss::kindle::Stream& s) { return s; });
  } catch (const pluss::Error& e) {
    std::cout << "map_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map_: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`map`](map.md): a new catalog instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="mask.html">
    <span class="label">Next</span>
    <span class="title">mask</span>
  </a>
</div>
