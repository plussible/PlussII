<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ed05254da343 -->

# Registry::equals

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
bool Registry::equals(const Registry& other) const
bool Registry::equals(const Registry& other, double atol, double rtol) const
```

## What It Does

Compares two registries: the same tracks in the same order and the same values. With tolerances, numbers that are close enough are equal.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry to compare with. |
| `atol, rtol` | Absolute and relative tolerance: two numbers are equal when their difference is at most `atol + rtol * |other|`. Without them the numbers must match exactly. |

## Returns

`true` when the registries are equal.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Equal contents.

<!-- example: scribble/reference/registry/equals_1.cpp -->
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
  std::cout << std::boolalpha << data.equals(data.copy()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

Different values.

<!-- example: scribble/reference/registry/equals_2.cpp -->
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
  const auto other = data.fillnull(0.0).rename("score", "points");
  std::cout << std::boolalpha << data.equals(other) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Values closer than the tolerances count as equal.

<!-- example: scribble/reference/registry/equals_3.cpp -->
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
  const auto other = Registry({{"score", Slot(pluss::make_series({3.0000001, 1.0, 4.0, 2.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  std::cout << std::boolalpha << data.equals(other) << " " << data.equals(other, 1e-3, 0.0) << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 4

Different track order is not equal.

<!-- example: scribble/reference/registry/equals_4.cpp -->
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
  const auto other = data.tracks({"visits", "score"});
  std::cout << std::boolalpha << data.equals(other) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/equals_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.equals(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "equals: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
equals: Registry::equals: undefined registry. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fingerprint`](fingerprint.md): a number for the contents
- [`compare`](compare.md): show the differences

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eq.html">
    <span class="label">Previous</span>
    <span class="title">eq</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>
