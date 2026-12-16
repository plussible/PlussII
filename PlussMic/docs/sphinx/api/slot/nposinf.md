<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 828891d2ef3f -->

# Slot::nposinf

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::int64_t pluss::scribble::Slot::nposinf() const
```

## What It Does

Counts the positions whose value is positive infinity. It is the number of true values `isposinf` gives. For both infinities add `nneginf`. Each cell of a slot that mixes kinds is counted on its own.

## Parameters

None.

## Returns

The number of positions, as `std::int64_t`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

The count of each kind of special value in six positions.

<!-- example: scribble/reference/slot/nposinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.nposinf() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 2

No special values gives zero.

<!-- example: scribble/reference/slot/nposinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.nposinf() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

Text and times are counted too (a missing value is the only thing they can lack).

<!-- example: scribble/reference/slot/nposinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.nposinf() << " " << times.nposinf() << "\n";
  return 0;
}
```

Output

```text
0 0
```
<!-- /example -->

### Example 4

A slot that mixes kinds is counted cell by cell.

<!-- example: scribble/reference/slot/nposinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.nposinf() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be counted.

<!-- example: scribble/reference/slot/nposinf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.nposinf() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nposinf: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isposinf`](isposinf.md): the same test, one answer per position
- [`nneginf`](nneginf.md): -infinity count
- [`dropposinf`](dropposinf.md): remove them
- [`fillposinf`](fillposinf.md): replace them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="nt.html">
    <span class="label">Next</span>
    <span class="title">nt</span>
  </a>
</div>
