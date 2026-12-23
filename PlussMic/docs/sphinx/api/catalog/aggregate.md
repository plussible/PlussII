<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d796d320eb6b -->

# Catalog::aggregate

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::aggregate(pluss::msharp::RangeView::Of<pluss::table::DataFrame::SummarySpec> specs) const
```

## What It Does

Computes named summaries, each a statistic of one key, and gives them together in one catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `specs` | One entry per summary: `output` (the name of the result key), `feature` (the key to summarise) and `op` (`Count`, `Ndistinct`, `Sum`, `Mean`, `Median`, `Min`, `Max`, `Std`, `Var` or `Prod`; default `Mean`). |

## Returns

A new `Catalog` with one key for each summary, named by `output`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Every statistic (Count, Ndistinct, Sum, Mean, Median, Min, Max, Std, Var, Prod)
- An unknown key and an undefined catalog

### Example 1

Name each summary, the key it reads and the statistic.

<!-- example: kindle/reference/catalog/aggregate_1.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"mean_score", "score", pluss::table::DataFrame::SummaryOp::Mean}, {"total_visits", "visits", pluss::table::DataFrame::SummaryOp::Sum}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [mean_score, total_visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
mean_score               | Series       | Series[float64]  | 1       | [2.5]                                            
total_visits             | Series       | Series[float64]  | 1       | [100]                                            
========================================================================================================================
```
<!-- /example -->

### Example 2

The `Count` statistic.

<!-- example: kindle/reference/catalog/aggregate_2.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"count", "score", pluss::table::DataFrame::SummaryOp::Count}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
count                    | Series       | Series[int64]    | 1       | [4]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

The `Ndistinct` statistic.

<!-- example: kindle/reference/catalog/aggregate_3.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"ndistinct", "score", pluss::table::DataFrame::SummaryOp::Ndistinct}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [ndistinct]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
ndistinct                | Series       | Series[int64]    | 1       | [4]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

The `Median` statistic.

<!-- example: kindle/reference/catalog/aggregate_4.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"median", "score", pluss::table::DataFrame::SummaryOp::Median}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [median]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
median                   | Series       | Series[float64]  | 1       | [2.5]                                            
========================================================================================================================
```
<!-- /example -->

### Example 5

The `Min` statistic.

<!-- example: kindle/reference/catalog/aggregate_5.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"min", "score", pluss::table::DataFrame::SummaryOp::Min}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [min]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
min                      | Series       | Series[float64]  | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 6

The `Max` statistic.

<!-- example: kindle/reference/catalog/aggregate_6.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"max", "score", pluss::table::DataFrame::SummaryOp::Max}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [max]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
max                      | Series       | Series[float64]  | 1       | [4]                                              
========================================================================================================================
```
<!-- /example -->

### Example 7

The `Std` statistic.

<!-- example: kindle/reference/catalog/aggregate_7.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"std", "score", pluss::table::DataFrame::SummaryOp::Std}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [std]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
std                      | Series       | Series[float64]  | 1       | [1.29099444874]                                  
========================================================================================================================
```
<!-- /example -->

### Example 8

The `Var` statistic.

<!-- example: kindle/reference/catalog/aggregate_8.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"var", "score", pluss::table::DataFrame::SummaryOp::Var}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [var]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
var                      | Series       | Series[float64]  | 1       | [1.66666666667]                                  
========================================================================================================================
```
<!-- /example -->

### Example 9

The `Prod` statistic.

<!-- example: kindle/reference/catalog/aggregate_9.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"prod", "score", pluss::table::DataFrame::SummaryOp::Prod}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [prod]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
prod                     | Series       | Series[float64]  | 1       | [24]                                             
========================================================================================================================
```
<!-- /example -->

### Example 10

An error: the key must exist.

<!-- example: kindle/reference/catalog/aggregate_10.cpp -->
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
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"x", "height", pluss::table::DataFrame::SummaryOp::Mean}};
  try {
    std::cout << data.aggregate(specs) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate: Catalog::aggregate: unknown key 'height'
```
<!-- /example -->

### Example 11

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/aggregate_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"x", "score", pluss::table::DataFrame::SummaryOp::Mean}};
    std::cout << data.aggregate(specs) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate: Catalog::aggregate: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reduce`](reduce.md): several statistics across keys
- [`describe`](describe.md): the usual summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add.html">
    <span class="label">Previous</span>
    <span class="title">add</span>
  </a>
  <a class="next-link" href="align.html">
    <span class="label">Next</span>
    <span class="title">align</span>
  </a>
</div>
