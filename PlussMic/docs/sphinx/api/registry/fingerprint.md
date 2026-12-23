<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5245a91e3b16 -->

# Registry::fingerprint

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::uint64_t pluss::scribble::Registry::fingerprint() const
```

## What It Does

Gives a number computed from the track names, their order and every value, so equal contents give equal numbers. It reads all the data once.

## Parameters

None.

## Returns

A 64-bit number.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Two registries built separately with the same tracks and values have the same fingerprint.

<!-- example: scribble/reference/registry/fingerprint_1.cpp -->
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
  const auto other = Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

Different values give a different fingerprint.

<!-- example: scribble/reference/registry/fingerprint_2.cpp -->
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
  std::cout << std::boolalpha << (data.fingerprint() == other.fingerprint()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

A copy has the same fingerprint.

<!-- example: scribble/reference/registry/fingerprint_3.cpp -->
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
  std::cout << std::boolalpha << (data.fingerprint() == data.copy().fingerprint()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fingerprint_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fingerprint() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fingerprint: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fingerprint: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stamp`](stamp.md): a cheaper token for the same storage
- [`equals`](equals.md): compare two registries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="floordiv.html">
    <span class="label">Next</span>
    <span class="title">floordiv</span>
  </a>
</div>
