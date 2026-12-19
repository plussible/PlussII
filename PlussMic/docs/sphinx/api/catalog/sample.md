<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c68e570c183e -->

# Catalog::sample

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::sample(std::int64_t n, std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Picks `n` entries at random without repeating one, keeping the rows whole across keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many entries to pick; more than there are gives all of them. |
| `random_state` | A seed. The same seed gives the same choice; without it the choice differs from run to run. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Two entries chosen at random; the same seed gives the same choice.

<!-- example: kindle/reference/catalog/sample_1.cpp -->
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
  std::cout << data.sample(2, 7) << "\n";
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

The same seed again gives the same entries.

<!-- example: kindle/reference/catalog/sample_2.cpp -->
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
  std::cout << data.sample(2, 7) << "\n";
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

### Example 3

A different seed may choose differently.

<!-- example: kindle/reference/catalog/sample_3.cpp -->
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
  std::cout << data.sample(2, 8) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1, 2]                                           
visits                   | Series       | Series[float64]  | 2       | [20, 40]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

Asking for more than there are gives all of them, in random order; the entries kept are counted.

<!-- example: kindle/reference/catalog/sample_4.cpp -->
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
  std::cout << data.sample(10, 1).keys("score").size() << "\n";
  return 0;
}
```

Output

```text
4
```
<!-- /example -->

### Example 5

An error: a negative count is refused.

<!-- example: kindle/reference/catalog/sample_5.cpp -->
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
  try {
    std::cout << data.sample(-1, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sample: Catalog::sample: n must be >= 0
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/sample_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.sample(1, 1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sample: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`take`](take.md): chosen positions
- [`shuffle`](shuffle.md): reorder every entry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rxor.html">
    <span class="label">Previous</span>
    <span class="title">rxor</span>
  </a>
  <a class="next-link" href="save_as.html">
    <span class="label">Next</span>
    <span class="title">save_as</span>
  </a>
</div>
