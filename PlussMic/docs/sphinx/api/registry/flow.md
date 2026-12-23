<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fc99e2b3a332 -->

# Registry::flow

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::flow(const std::function<pluss::scribble::Registry(const pluss::scribble::Registry&)>& fn) const
```

## What It Does

Passes the whole registry to your function and returns what it gives, so that your own steps read in order with the built-in ones.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole registry. |

## Returns

The `Registry` your function returns.

## Errors

Raises `pluss::Error` when the function is empty or returns a registry that was declared without a value.

## Practical Examples

### Example 1

Chain your own step into a sequence of calls.

<!-- example: scribble/reference/registry/flow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.flow([](const Registry& all) { return all.head(2); }).shift() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 2      | [NULL, 3]
visits | Series | 2      | [NULL, 10]
========================================================================================================================
```
<!-- /example -->

### Example 2

The function sees everything.

<!-- example: scribble/reference/registry/flow_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.flow([](const Registry& all) { return Registry({{"total", all.tracks("score").add(all.tracks("visits"))}}); }) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
total | Series | 5      | [13, 21, 34, ..., 55]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the function must return a registry.

<!-- example: scribble/reference/registry/flow_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.flow([](const Registry&) { return Registry(); }).nstate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Registry::flow: callback returned undefined. The function must return a value for every call.
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/flow_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.flow([](const Registry& all) { return all; }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "flow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
flow: Registry::flow: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fold`](fold.md): a slot result
- [`transform`](transform.md): apply a function to every track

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
