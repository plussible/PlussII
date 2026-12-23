<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5d53324e7636 -->

# Axel::aggregate_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Axel::aggregate_depth(const std::function<pluss::scribble::Registry(const std::vector<pluss::scribble::Registry>&)>& fn) const
```

## What It Does

Hands the vector of registries to a function that combines them into one registry. Use it for a reduction across depth that [`sum_depth`](sum_depth.md) and its neighbours do not cover.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once with every registry in depth order; returns the combined `Registry`. |

## Returns

The `Registry` the function returns.

## Errors

Raises `pluss::Error` when the function is empty, and when the axel was declared without a value.

## Practical Examples

### Example 1

Keep only the last registry.

<!-- example: scribble/reference/axel/aggregate_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.aggregate_depth([](const std::vector<Registry>& all) { return all.back(); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [2, 7, 1]
visits | Series | 3      | [40, 50, 60]
========================================================================================================================
```
<!-- /example -->

### Example 2

Count the registries in a one-state registry.

<!-- example: scribble/reference/axel/aggregate_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.aggregate_depth([](const std::vector<Registry>& all) { return Registry({{"depth", Slot(pluss::make_series({static_cast<double>(all.size())}))}}); }) << "\n";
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
depth | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 3

The function sees every registry in depth order.

<!-- example: scribble/reference/axel/aggregate_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
      Registry({{"score", Slot(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Slot(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Slot(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.aggregate_depth([](const std::vector<Registry>& all) { return all.front(); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 1, 4]
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: scribble/reference/axel/aggregate_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  try {
    std::cout << data.aggregate_depth(std::function<Registry(const std::vector<Registry>&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Axel::aggregate_depth: reducer function is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/aggregate_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const Axel data;
  try {
    std::cout << data.aggregate_depth([](const std::vector<Registry>& all) { return all.front(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "aggregate_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate_depth: Axel::aggregate_depth: axel undefined
```
<!-- /example -->

## See Also

- [`sum_depth`](sum_depth.md): add across depth
- [`mean_depth`](mean_depth.md): average across depth
- [`map_registries`](map_registries.md): work registry by registry

<div class="pluss-inline-prev-next">
  <a class="next-link" href="align_depth.html">
    <span class="label">Next</span>
    <span class="title">align_depth</span>
  </a>
</div>
