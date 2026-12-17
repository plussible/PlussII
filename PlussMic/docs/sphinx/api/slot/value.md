<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 72e4e6081321 -->

# Slot::value

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::value() const
```

## What It Does

Gives the single value of a one-position slot. Reductions and element access give such single values.

## Parameters

None.

## Returns

A `SlotValue`; read it with `as_series()`, `as_note()`, `as_timeline()`, `as_duration()`, `to_dbl()`, `to_int()` or `to_str()`.

## Errors

Raises `pluss::Error` when there is not exactly one value, and when the slot was declared without a value.

## Practical Examples

### Example 1

The value of a one-position selection.

<!-- example: scribble/reference/slot/value_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(1).value().as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[3]
```
<!-- /example -->

### Example 2

Read it as a plain number.

<!-- example: scribble/reference/slot/value_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(1).value().to_dbl() << "\n";
  return 0;
}
```

Output

```text
3
```
<!-- /example -->

### Example 3

Text.

<!-- example: scribble/reference/slot/value_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.head(1).value().to_str() << "\n";
  return 0;
}
```

Output

```text
fig
```
<!-- /example -->

### Example 4

An error: more than one value.

<!-- example: scribble/reference/slot/value_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.value().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
value: Slot::value: the slot has 5 cells; pick one out first (slice, take, head)
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/value_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.value().to_dbl() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "value: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
value: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`size`](size.md): how many there are
- [`take`](take.md): pick positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unname.html">
    <span class="label">Previous</span>
    <span class="title">unname</span>
  </a>
  <a class="next-link" href="var.html">
    <span class="label">Next</span>
    <span class="title">var</span>
  </a>
</div>
