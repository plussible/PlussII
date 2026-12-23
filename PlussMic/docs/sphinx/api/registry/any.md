<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 006b6b23e56d -->

# Registry::any

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::any(bool skipnull = true) const
pluss::scribble::Slot pluss::scribble::Registry::any(pluss::kindle::Axis axis, bool skipnull = true) const
```

## What It Does

Gives true when at least one value is true or nonzero: for each track, or for each state across the tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) works on each track; `Axis::Field` across tracks. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |

## Returns

A `Slot` of true and false.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Without an axis and with one
- skipnull true and false
- A missing value
- An undefined registry

### Example 1

Whether at least one value is true or nonzero, for each track.

<!-- example: scribble/reference/registry/any_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0, 1.0}))},
      {"y", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks, for each state.

<!-- example: scribble/reference/registry/any_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0, 1.0}))},
      {"y", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 3

A missing value is skipped by default.

<!-- example: scribble/reference/registry/any_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any() << "\n";
  return 0;
}
```

Output

```text
0  true
ptype: Series
```
<!-- /example -->

### Example 4

With `skipnull` false, a missing value makes the result missing.

<!-- example: scribble/reference/registry/any_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(false) << "\n";
  return 0;
}
```

Output

```text
0  NULL
ptype: Null
```
<!-- /example -->

### Example 5

With an axis and `skipnull` together.

<!-- example: scribble/reference/registry/any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto base = Registry({
      {"x", Slot(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(pluss::scribble::Axis::Field, false) << "\n";
  return 0;
}
```

Output

```text
0  true
1  NULL
2  true
ptype: Series
```
<!-- /example -->

### Example 6

An error: the tracks must hold true and false.

<!-- example: scribble/reference/registry/any_6.cpp -->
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
  try {
    std::cout << data.any() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: Registry::any: track 'score': Slot::any is only valid for Bool Series payload
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/any_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.any() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: Registry::any: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`count`](count.md): count the values
- [`all`](all.md): the other

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="all.html">
    <span class="label">Previous</span>
    <span class="title">all</span>
  </a>
  <a class="next-link" href="arrange.html">
    <span class="label">Next</span>
    <span class="title">arrange</span>
  </a>
</div>
