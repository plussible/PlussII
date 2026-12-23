<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd7bb17d3cfb -->

# Catalog::flow

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::flow(const std::function<pluss::kindle::Catalog(const pluss::kindle::Catalog&)>& fn) const
```

## What It Does

Passes the whole catalog to your function and returns what it gives, so that your own steps read in order with the built-in ones.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole catalog. |

## Returns

The `Catalog` your function returns.

## Errors

Raises `pluss::Error` when the function is empty or returns a catalog that was declared without a value.

## Practical Examples

### Example 1

Chain your own step into a sequence of calls.

<!-- example: kindle/reference/catalog/flow_1.cpp -->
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
  std::cout << data.flow([](const Catalog& all) { return all.head(2); }).shift() << "\n";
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
score                    | Series       | Series[float64]  | 2       | [NULL, 3]                                        
visits                   | Series       | Series[float64]  | 2       | [NULL, 10]                                       
========================================================================================================================
```
<!-- /example -->

### Example 2

The function sees everything.

<!-- example: kindle/reference/catalog/flow_2.cpp -->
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
  std::cout << data.flow([](const Catalog& all) { return all.keys("score").add(all.keys("visits")).catify("total"); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [total]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
total                    | Series       | Series[float64]  | 5       | [13, 21, 34, ..., 55]                            
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the function must return a catalog.

<!-- example: kindle/reference/catalog/flow_3.cpp -->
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
  try {
    std::cout << data.flow([](const Catalog&) { return Catalog(); }).nentries() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Catalog::flow: callback returned undefined. The function must return a value for every call.
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/flow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.flow([](const Catalog& all) { return all; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Catalog::flow: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fold`](fold.md): a stream result
- [`transform`](transform.md): apply a function to every key

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="floordiv.html">
    <span class="label">Previous</span>
    <span class="title">floordiv</span>
  </a>
  <a class="next-link" href="fold.html">
    <span class="label">Next</span>
    <span class="title">fold</span>
  </a>
</div>
