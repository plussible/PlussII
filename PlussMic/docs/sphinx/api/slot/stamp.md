<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd286dc1ef2e -->

# Slot::stamp

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::uint64_t pluss::scribble::Slot::stamp() const
```

## What It Does

Gives a number that identifies this slot's data as it is now, so that a cache can tell whether an earlier result still applies.

## Parameters

None.

## Returns

A `std::uint64_t`. Its value differs between runs; compare two, do not store one.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Asking twice gives the same number.

<!-- example: scribble/reference/slot/stamp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.stamp() == data.stamp()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy of the handle refers to the same data.

<!-- example: scribble/reference/slot/stamp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Slot second = data;
  std::cout << std::boolalpha << (data.stamp() == second.stamp()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Equal contents built separately have different stamps.

<!-- example: scribble/reference/slot/stamp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto other = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.stamp() == other.stamp()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/stamp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << std::boolalpha << (data.stamp() == 0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stamp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stamp: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sort.html">
    <span class="label">Previous</span>
    <span class="title">sort</span>
  </a>
  <a class="next-link" href="std.html">
    <span class="label">Next</span>
    <span class="title">std</span>
  </a>
</div>
