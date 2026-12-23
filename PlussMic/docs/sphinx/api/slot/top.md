<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2c36f1802da3 -->

# Slot::top

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::top(std::int64_t n) const
pluss::scribble::Slot pluss::scribble::Slot::top(std::int64_t n, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the `n` largest values. It is a shorter way to sort and take from the start.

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

The two largest values.

<!-- example: scribble/reference/slot/top_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.top(2) << "\n";
  return 0;
}
```

Output

```text
0  5
1  4
ptype: Series
```
<!-- /example -->

### Example 2

Asking for more than there are gives what there is; missing values come last.

<!-- example: scribble/reference/slot/top_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.top(10) << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
2  1
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Text is ordered as text.

<!-- example: scribble/reference/slot/top_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.top(2) << "\n";
  return 0;
}
```

Output

```text
0  pear
1  kiwi
ptype: Note
```
<!-- /example -->

### Example 4

A mixed slot is searched one kind at a time.

<!-- example: scribble/reference/slot/top_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.top(2, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
ptype: Series
```
<!-- /example -->

### Example 5

An error: the count cannot be negative.

<!-- example: scribble/reference/slot/top_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.top(-1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Slot::top: n must be >= 0
```
<!-- /example -->

## See Also

- [`bottom`](bottom.md): the other end
- [`sort`](sort.md): all values in order
- [`rank`](rank.md): each value's place

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="transform.html">
    <span class="label">Next</span>
    <span class="title">transform</span>
  </a>
</div>
