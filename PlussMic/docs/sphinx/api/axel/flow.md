<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 55eae2a2b69e -->

# Axel::flow

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::flow(const std::function<pluss::scribble::Axel(const pluss::scribble::Axel&)>& fn) const
```

## What It Does

Hands the whole axel to a function and returns what the function returns. It lets a chain of calls continue through a step written as a function.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | Called once with the axel; returns an `Axel`. |

## Returns

The `Axel` the function returns.

## Errors

Raises `pluss::Error` when the function is empty or returns an undefined axel.

## Practical Examples

### Example 1

A step that keeps the first registry.

<!-- example: scribble/reference/axel/flow_1.cpp -->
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
  std::cout << data.flow([](const Axel& a) { return a.head(1); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 1 registries
fields           | 2 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 2
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 2

The function can be named, so the chain reads in order.

<!-- example: scribble/reference/axel/flow_2.cpp -->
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
  const auto first_only = [](const Axel& a) { return a.head(1); };
  std::cout << data.flow(first_only).flow([](const Axel& a) { return a.tracks({"score"}); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Axel
------------------------------------------------------------------------------------------------------------------------
fact             | value
------------------------------------------------------------------------------------------------------------------------
depth            | 1 registries
fields           | 1 each
states per field | 3 each
field names      | the same in every registry
ptypes           | Series × 1
depth labels     | none
========================================================================================================================
```
<!-- /example -->

### Example 3

The input is passed unchanged.

<!-- example: scribble/reference/axel/flow_3.cpp -->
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
  std::cout << data.flow([](const Axel& a) { return a; }).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: an empty function.

<!-- example: scribble/reference/axel/flow_4.cpp -->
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
    std::cout << data.flow(std::function<Axel(const Axel&)>{}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Axel::flow: callback is empty. Pass a function here, such as a lambda: [](const auto& x) { return ...; }.
```
<!-- /example -->

### Example 5

An error: a function that returns an undefined axel.

<!-- example: scribble/reference/axel/flow_5.cpp -->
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
    std::cout << data.flow([](const Axel&) { return Axel(); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Axel::flow: callback returned an undefined Axel
```
<!-- /example -->

## See Also

- [`map_registries`](map_registries.md): work registry by registry
- [`aggregate_depth`](aggregate_depth.md): combine registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillposinf.html">
    <span class="label">Previous</span>
    <span class="title">fillposinf</span>
  </a>
  <a class="next-link" href="freq.html">
    <span class="label">Next</span>
    <span class="title">freq</span>
  </a>
</div>
