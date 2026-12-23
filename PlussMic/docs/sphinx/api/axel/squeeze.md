<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b215bf9575a4 -->

# Axel::squeeze

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Axel::squeeze() const
```

## What It Does

Turns an axel of exactly one registry into that registry. It is the way back from a stack of depth 1 to the flat form.

## Parameters

None.

## Returns

A `Registry`: the only registry of the axel.

## Errors

Raises `pluss::Error` when the depth is not 1, and when the axel was declared without a value.

## Practical Examples

### Example 1

A one-registry axel becomes its registry.

<!-- example: scribble/reference/axel/squeeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << data.squeeze() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

A depth selection first, then the registry.

<!-- example: scribble/reference/axel/squeeze_2.cpp -->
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
  std::cout << data.head(1).squeeze() << "\n";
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

### Example 3

The result is the same registry that `registry(0)` gives.

<!-- example: scribble/reference/axel/squeeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}}),
  });
  std::cout << std::boolalpha << (data.squeeze().tracks() == data.registry(0).tracks()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: more than one registry.

<!-- example: scribble/reference/axel/squeeze_4.cpp -->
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
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Axel::squeeze requires depth == 1
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/squeeze_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.squeeze() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "squeeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
squeeze: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`registry`](registry.md): a registry by position
- [`head`](head.md): the first registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort_depth.html">
    <span class="label">Previous</span>
    <span class="title">sort_depth</span>
  </a>
  <a class="next-link" href="std_depth.html">
    <span class="label">Next</span>
    <span class="title">std_depth</span>
  </a>
</div>
