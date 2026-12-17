<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 255e8f05fef0 -->

# Slot::take

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::take(std::span<const std::int64_t> indices) const
```

## What It Does

Gives the values at the positions you list, in the order you list them. A position may be repeated.

## Parameters

| Parameter | Meaning |
|---|---|
| `indices` | The positions, counted from 0, as a `std::vector<std::int64_t>` or an array. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when a position is outside the slot, and when the slot was declared without a value.

## Practical Examples

### Example 1

Positions in any order, with a repeat.

<!-- example: scribble/reference/slot/take_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const std::vector<std::int64_t> positions{4, 0, 0};
  std::cout << data.take(positions) << "\n";
  return 0;
}
```

Output

```text
0  5
1  3
2  3
ptype: Series
```
<!-- /example -->

### Example 2

Text is taken the same way.

<!-- example: scribble/reference/slot/take_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const std::vector<std::int64_t> positions{2, 0};
  std::cout << data.take(positions) << "\n";
  return 0;
}
```

Output

```text
0  pear
1  fig
ptype: Note
```
<!-- /example -->

### Example 3

A missing value stays missing.

<!-- example: scribble/reference/slot/take_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  const std::vector<std::int64_t> positions{1, 2};
  std::cout << data.take(positions) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: there is no position 9.

<!-- example: scribble/reference/slot/take_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const std::vector<std::int64_t> positions{9};
  try {
    std::cout << data.take(positions) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
take: Slot::at: index out of bounds. A position counts from 0 up to the length minus 1; size() gives the length.
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/take_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <cstdint>
#include <iostream>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  const std::vector<std::int64_t> positions{0};
  try {
    std::cout << data.take(positions) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "take: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
take: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): a range of positions
- [`filter`](filter.md): positions chosen by true and false
- [`head`](head.md): the first positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tail.html">
    <span class="label">Previous</span>
    <span class="title">tail</span>
  </a>
  <a class="next-link" href="tl.html">
    <span class="label">Next</span>
    <span class="title">tl</span>
  </a>
</div>
