<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 97838800ae68 -->

# Slot::arrange

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::arrange(bool ascending = true, bool nulls_last = true) const
pluss::scribble::Slot pluss::scribble::Slot::arrange(bool ascending, bool nulls_last, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the values in order: numbers by size, text in dictionary order. `sort` does the same.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (the default) puts the smallest first. |
| `nulls_last` | True (the default) puts missing values at the end, false at the start. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells follow the sorted ones, unchanged. |

## Returns

A new `Slot`. The original is unchanged.

## Errors

Raises `pluss::Error` when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

Ascending by default.

<!-- example: scribble/reference/slot/arrange_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.arrange() << "\n";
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

### Example 2

Descending, here for text.

<!-- example: scribble/reference/slot/arrange_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.arrange(false) << "\n";
  return 0;
}
```

Output

```text
0  pear
1  kiwi
2  fig
3  fig
4  apple
ptype: Note
```
<!-- /example -->

### Example 3

Missing values go last by default; `false` as the second argument puts them first.

<!-- example: scribble/reference/slot/arrange_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.arrange() << "\n";
  std::cout << data.arrange(true, false) << "\n";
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

0  NULL
1  NULL
2  1
3  3
4  4
ptype: Series
```
<!-- /example -->

### Example 4

Integers are ordered as numbers.

<!-- example: scribble/reference/slot/arrange_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(0, 4, pluss::ScalarType::Int64));
  std::cout << data.arrange(false) << "\n";
  return 0;
}
```

Output

```text
0  3
1  2
2  1
3  0
ptype: Series
```
<!-- /example -->

### Example 5

A mixed slot is sorted one kind at a time.

<!-- example: scribble/reference/slot/arrange_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.arrange(true, true, pluss::scribble::Policy::series_only) << "\n";
  std::cout << mixed.arrange(true, true, pluss::scribble::Policy::note_only) << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  4
3  fig
4  apple
ptype: Mixed (Series, Note)

0  apple
1  fig
2  3
3  1
4  4
ptype: Mixed (Note, Series)
```
<!-- /example -->

### Example 6

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/arrange_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.arrange() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): the same ordering
- [`rank`](rank.md): each value's place in the order
- [`top`](top.md): the largest values
- [`bottom`](bottom.md): the smallest values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="append.html">
    <span class="label">Previous</span>
    <span class="title">append</span>
  </a>
  <a class="next-link" href="as_duration.html">
    <span class="label">Next</span>
    <span class="title">as_duration</span>
  </a>
</div>
