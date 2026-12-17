<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e4ecefa27d7c -->

# Slot::astype

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::astype(pluss::codem::ScalarType dtype) const
```

## What It Does

Changes the number type of the values. Use `cast` to change the kind, for example text to numbers.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The `pluss::ScalarType` to convert to. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Change whole numbers to decimals.

<!-- example: scribble/reference/slot/astype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(0, 3, pluss::ScalarType::Int64));
  std::cout << data.astype(pluss::ScalarType::Float64) << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2
ptype: Series
```
<!-- /example -->

### Example 2

Decimals cut to whole numbers.

<!-- example: scribble/reference/slot/astype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.9, -1.9}));
  std::cout << data.astype(pluss::ScalarType::Int64) << "\n";
  return 0;
}
```

Output

```text
0  1
1  -1
ptype: Series
```
<!-- /example -->

### Example 3

Missing values stay missing.

<!-- example: scribble/reference/slot/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.astype(pluss::ScalarType::Float32) << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/astype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.astype(pluss::ScalarType::Float32) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cast`](cast.md): change the kind
- [`dtype`](dtype.md): the current type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_timeline.html">
    <span class="label">Previous</span>
    <span class="title">as_timeline</span>
  </a>
  <a class="next-link" href="between.html">
    <span class="label">Next</span>
    <span class="title">between</span>
  </a>
</div>
