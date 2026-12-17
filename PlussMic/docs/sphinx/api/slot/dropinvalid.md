<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0de526189ef -->

# Slot::dropinvalid

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::dropinvalid() const
```

## What It Does

Removes what cannot be used in a calculation: missing values and, among numbers, not-a-number and infinity.

## Parameters

None.

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Missing, not-a-number and infinity together.

<!-- example: scribble/reference/slot/dropinvalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 2.0}),
      pluss::make_series({true, true, true, false}));
  std::cout << data.dropinvalid() << "\n";
  return 0;
}
```

Output

```text
0  1
ptype: Series
```
<!-- /example -->

### Example 2

Clean data is untouched.

<!-- example: scribble/reference/slot/dropinvalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.dropinvalid() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Text is only invalid where missing.

<!-- example: scribble/reference/slot/dropinvalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a", "b"}), pluss::make_series({true, false}));
  std::cout << data.dropinvalid() << "\n";
  return 0;
}
```

Output

```text
0  a
ptype: Note
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/dropinvalid_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.dropinvalid() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropinvalid: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`invalid`](invalid.md): find them
- [`isnull`](isnull.md): missing values only

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropinf.html">
    <span class="label">Previous</span>
    <span class="title">dropinf</span>
  </a>
  <a class="next-link" href="dropnan.html">
    <span class="label">Next</span>
    <span class="title">dropnan</span>
  </a>
</div>
