<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a3c57cc34ac -->

# Catalog::take

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::take(std::span<const std::int64_t> indices) const
```

## What It Does

Picks entries by position, in the order given. A position may repeat.

## Parameters

| Parameter | Meaning |
|---|---|
| `indices` | The positions to take, counted from 0. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Entries by position, in the order given.

<!-- example: kindle/reference/catalog/take_1.cpp -->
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
  const std::vector<std::int64_t> picks = {3, 0};
  std::cout << data.take(picks) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [2, 3]                                           
visits                   | Series       | Series[float64]  | 2       | [40, 10]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A position may repeat.

<!-- example: kindle/reference/catalog/take_2.cpp -->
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
  const std::vector<std::int64_t> picks = {1, 1, 2};
  std::cout << data.take(picks) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [1, 1, 4]                                        
visits                   | Series       | Series[float64]  | 3       | [20, 20, 30]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

No positions gives empty keys.

<!-- example: kindle/reference/catalog/take_3.cpp -->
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
  const std::vector<std::int64_t> picks = {};
  std::cout << data.take(picks) << "\n";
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
score                    | Series       | Series[float64]  | 0       | []                                               
visits                   | Series       | Series[float64]  | 0       | []                                               
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a position past the end is refused.

<!-- example: kindle/reference/catalog/take_4.cpp -->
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
  const std::vector<std::int64_t> picks = {9};
  try {
    std::cout << data.take(picks) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
take: Catalog: index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/take_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const std::vector<std::int64_t> picks = {0};
    std::cout << data.take(picks) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
take: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): a range
- [`sample`](sample.md): random positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="tally.html">
    <span class="label">Next</span>
    <span class="title">tally</span>
  </a>
</div>
