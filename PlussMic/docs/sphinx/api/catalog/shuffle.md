<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 08e7ce72981e -->

# Catalog::shuffle

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Puts the rows in random order. All keys move together, so each row stays whole.

## Parameters

| Parameter | Meaning |
|---|---|
| `random_state` | A seed. The same seed gives the same order; without one the order is different each time. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The same rows in a random order, the same order for every key.

<!-- example: kindle/reference/catalog/shuffle_1.cpp -->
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
  std::cout << data.shuffle(7) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [4, 1, 5, ..., 1]                                
visits                   | Series       | Series[float64]  | 5       | [30, 40, 50, ..., 20]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

The same seed always gives the same order.

<!-- example: kindle/reference/catalog/shuffle_2.cpp -->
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
  std::cout << std::boolalpha << (data.shuffle(7).keys("score").fingerprint() == data.shuffle(7).keys("score").fingerprint()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

A different seed, a different order.

<!-- example: kindle/reference/catalog/shuffle_3.cpp -->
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
  std::cout << data.shuffle(8) << "\n";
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
score                    | Series       | Series[float64]  | 5       | [1, 1, 4, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [20, 40, 30, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

Without a seed the order differs from run to run.

<!-- example: kindle/reference/catalog/shuffle_4.cpp -->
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
  std::cout << data.shuffle().nentries() << "\n";
  return 0;
}
```

Output

```text
5
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/shuffle_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.shuffle(7) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reshuffle`](reshuffle.md): shuffle the keys instead
- [`sample`](sample.md): pick rows at random

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shownull.html">
    <span class="label">Previous</span>
    <span class="title">shownull</span>
  </a>
  <a class="next-link" href="similarity.html">
    <span class="label">Next</span>
    <span class="title">similarity</span>
  </a>
</div>
