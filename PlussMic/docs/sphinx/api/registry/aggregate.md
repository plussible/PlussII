<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7112e5f73df5 -->

# Registry::aggregate

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::aggregate(pluss::msharp::RangeView::Of<pluss::table::DataFrame::SummarySpec> specs) const
```

## What It Does

Computes named summaries, each a statistic of one track, and gives them together in one registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `specs` | One state per summary: `output` (the name of the result track), `feature` (the track to summarise) and `op` (`Count`, `Ndistinct`, `Sum`, `Mean`, `Median`, `Min`, `Max`, `Std`, `Var` or `Prod`; default `Mean`). |

## Returns

A new `Registry` with one track for each summary, named by `output`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Every statistic (Count, Ndistinct, Sum, Mean, Median, Min, Max, Std, Var, Prod)
- An unknown track and an undefined registry

### Example 1

Name each summary, the track it reads and the statistic.

<!-- example: scribble/reference/registry/aggregate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"mean_score", "score", pluss::table::DataFrame::SummaryOp::Mean}, {"total_visits", "visits", pluss::table::DataFrame::SummaryOp::Sum}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track        | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
mean_score   | Series | 1      | [2.5]
total_visits | Series | 1      | [100]
========================================================================================================================
```
<!-- /example -->

### Example 2

The `Count` statistic.

<!-- example: scribble/reference/registry/aggregate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"count", "score", pluss::table::DataFrame::SummaryOp::Count}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
count | Series | 1      | [4]
========================================================================================================================
```
<!-- /example -->

### Example 3

The `Ndistinct` statistic.

<!-- example: scribble/reference/registry/aggregate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"ndistinct", "score", pluss::table::DataFrame::SummaryOp::Ndistinct}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track     | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
ndistinct | Series | 1      | [4]
========================================================================================================================
```
<!-- /example -->

### Example 4

The `Median` statistic.

<!-- example: scribble/reference/registry/aggregate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"median", "score", pluss::table::DataFrame::SummaryOp::Median}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
median | Series | 1      | [2.5]
========================================================================================================================
```
<!-- /example -->

### Example 5

The `Min` statistic.

<!-- example: scribble/reference/registry/aggregate_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"min", "score", pluss::table::DataFrame::SummaryOp::Min}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
min   | Series | 1      | [1]
========================================================================================================================
```
<!-- /example -->

### Example 6

The `Max` statistic.

<!-- example: scribble/reference/registry/aggregate_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"max", "score", pluss::table::DataFrame::SummaryOp::Max}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
max   | Series | 1      | [4]
========================================================================================================================
```
<!-- /example -->

### Example 7

The `Std` statistic.

<!-- example: scribble/reference/registry/aggregate_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"std", "score", pluss::table::DataFrame::SummaryOp::Std}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
std   | Series | 1      | [1.290994449]
========================================================================================================================
```
<!-- /example -->

### Example 8

The `Var` statistic.

<!-- example: scribble/reference/registry/aggregate_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"var", "score", pluss::table::DataFrame::SummaryOp::Var}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
var   | Series | 1      | [1.666666667]
========================================================================================================================
```
<!-- /example -->

### Example 9

The `Prod` statistic.

<!-- example: scribble/reference/registry/aggregate_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<pluss::table::DataFrame::SummarySpec> specs = {{"prod", "score", pluss::table::DataFrame::SummaryOp::Prod}};
  std::cout << data.aggregate(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
prod  | Series | 1      | [24]
========================================================================================================================
```
<!-- /example -->

### Example 10

An error: the track must exist.

<!-- example: scribble/reference/registry/aggregate_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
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
aggregate: Registry::aggregate: unknown track 'height'
```
<!-- /example -->

### Example 11

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/aggregate_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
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
aggregate: Registry::aggregate: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`reduce`](reduce.md): several statistics across tracks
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
