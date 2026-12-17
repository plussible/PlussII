<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 69e9a946d502 -->

# Slot::tail

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::tail(std::int64_t n = 5) const
```

## What It Does

Gives the last `n` positions, in their original order. Use it to look at one end of a long slot; use `slice` for a range in the middle.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many positions to keep (default 5). A value larger than the length keeps everything, and a negative value keeps nothing. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Without an argument, up to five positions.

<!-- example: scribble/reference/slot/tail_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(0, 8, pluss::ScalarType::Int64));
  std::cout << data.tail() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  5
3  6
4  7
ptype: Series
```
<!-- /example -->

### Example 2

A chosen number, and a number larger than the length.

<!-- example: scribble/reference/slot/tail_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.tail(2) << "\n";
  std::cout << data.tail(99).size() << "\n";
  return 0;
}
```

Output

```text
0  1
1  5
ptype: Series

5
```
<!-- /example -->

### Example 3

Missing values come along.

<!-- example: scribble/reference/slot/tail_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.tail(2) << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/tail_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.tail() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tail: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tail: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`head`](head.md): the first positions
- [`slice`](slice.md): a range of positions
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tabelize.html">
    <span class="label">Previous</span>
    <span class="title">tabelize</span>
  </a>
  <a class="next-link" href="take.html">
    <span class="label">Next</span>
    <span class="title">take</span>
  </a>
</div>
