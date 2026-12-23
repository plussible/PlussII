<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 274e08df6610 -->

# Slot::shuffle

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Gives all the values in random order.

## Parameters

| Parameter | Meaning |
|---|---|
| `random_state` | The seed. Leave it out for a different order each run. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

A seed makes the order repeat.

<!-- example: scribble/reference/slot/shuffle_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shuffle(5) << "\n";
  std::cout << data.shuffle(5) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  5
3  1
4  4
ptype: Series

0  3
1  1
2  5
3  1
4  4
ptype: Series
```
<!-- /example -->

### Example 2

Without a seed the order differs, but the values are the same.

<!-- example: scribble/reference/slot/shuffle_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shuffle().sort() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  3
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Text shuffles the same way.

<!-- example: scribble/reference/slot/shuffle_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.shuffle(2) << "\n";
  return 0;
}
```

Output

```text
0  kiwi
1  pear
2  fig
3  fig
4  apple
ptype: Note
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/shuffle_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.shuffle(1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: Slot::shuffle: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sample`](sample.md): a random part
- [`sort`](sort.md): put the values back in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
