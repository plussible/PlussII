<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 89ce5c5333e2 -->

# Slot::bottom

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::bottom(std::int64_t n) const
pluss::scribble::Slot pluss::scribble::Slot::bottom(std::int64_t n, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the `n` smallest values. It is a shorter way to sort and take from the start.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many values to keep. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells are left out. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` for a negative `n` and when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

The two smallest values.

<!-- example: scribble/reference/slot/bottom_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bottom(2) << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
ptype: Series
```
<!-- /example -->

### Example 2

Asking for more than there are gives what there is; missing values come last.

<!-- example: scribble/reference/slot/bottom_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.bottom(10) << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  4
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Text is ordered as text.

<!-- example: scribble/reference/slot/bottom_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.bottom(2) << "\n";
  return 0;
}
```

Output

```text
0  apple
1  fig
ptype: Note
```
<!-- /example -->

### Example 4

A mixed slot is searched one kind at a time.

<!-- example: scribble/reference/slot/bottom_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.bottom(2, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
ptype: Series
```
<!-- /example -->

### Example 5

An error: the count cannot be negative.

<!-- example: scribble/reference/slot/bottom_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bottom(-1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Slot::bottom: n must be >= 0
```
<!-- /example -->

## See Also

- [`top`](top.md): the other end
- [`sort`](sort.md): all values in order
- [`rank`](rank.md): each value's place

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="bounded.html">
    <span class="label">Next</span>
    <span class="title">bounded</span>
  </a>
</div>
