<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1ac2393a4917 -->

# Slot::invalid

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::invalid() const
```

## What It Does

Marks what cannot be used in a calculation: missing values and, among numbers, not-a-number and infinity.

## Parameters

None.

## Returns

A `Slot` of true and false.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Missing, not-a-number and infinity together.

<!-- example: scribble/reference/slot/invalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.0}),
      pluss::make_series({true, true, true, false}));
  std::cout << data.invalid() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 2

Clean data is all false.

<!-- example: scribble/reference/slot/invalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.invalid() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
ptype: Series
```
<!-- /example -->

### Example 3

Text is only invalid where missing.

<!-- example: scribble/reference/slot/invalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  std::cout << data.invalid() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/invalid_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.invalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "invalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
invalid: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dropinvalid`](dropinvalid.md): remove them
- [`isnull`](isnull.md): missing values only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="interp.html">
    <span class="label">Previous</span>
    <span class="title">interp</span>
  </a>
  <a class="next-link" href="isfinite.html">
    <span class="label">Next</span>
    <span class="title">isfinite</span>
  </a>
</div>
