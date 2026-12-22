<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 23d72d4b7b74 -->

# Archive::aggregate_depth

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::aggregate_depth(const std::function<pluss::kindle::Catalog(const std::vector<pluss::kindle::Catalog>&)>& fn) const
```

## What It Does

Hands the vector of catalogs to a function that combines them into one catalog. Use it for a reduction across depth that [`sum_depth`](sum_depth.md) and its neighbours do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once with every catalog in depth order; returns the combined `Catalog`. |

## Returns

The `Catalog` the function returns.

## Errors

Raises `pluss::Error` when the function is empty, and when the archive was declared without a value.

## Practical Examples

### Example 1

Take the first and last catalogs and keep what they share.

<!-- example: kindle/reference/archive/aggregate_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.aggregate_depth([](const std::vector<Catalog>& all) { return all.back(); }) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [2, 7, 1]                                        
visits                   | Series       | Series[float64]  | 3       | [40, 50, 60]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Count the catalogs in a one-record catalog.

<!-- example: kindle/reference/archive/aggregate_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.aggregate_depth([](const std::vector<Catalog>& all) { return Catalog({{"depth", Stream(pluss::make_series({static_cast<double>(all.size())}))}}); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [depth]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
depth                    | Series       | Series[float64]  | 1       | [2]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

The function sees every catalog in depth order.

<!-- example: kindle/reference/archive/aggregate_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Stream(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Stream(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.aggregate_depth([](const std::vector<Catalog>& all) { return all.front(); }) << "\n";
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
score                    | Series       | Series[float64]  | 3       | [3, 1, 4]                                        
visits                   | Series       | Series[float64]  | 3       | [10, 20, 30]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: kindle/reference/archive/aggregate_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.aggregate_depth(std::function<Catalog(const std::vector<Catalog>&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Archive::aggregate_depth: reducer function is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/aggregate_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const Archive data;
  try {
    std::cout << data.aggregate_depth([](const std::vector<Catalog>& all) { return all.front(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum_depth`](sum_depth.md): add across depth
- [`mean_depth`](mean_depth.md): average across depth
- [`map_catalogs`](map_catalogs.md): work catalog by catalog

<div class="pluss-inline-prev-next">
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>
