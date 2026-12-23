<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1370092b46e9 -->

# Slot::duplicated

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::duplicated(bool keep_first = true, bool keep_last = false) const
pluss::scribble::Slot pluss::scribble::Slot::duplicated(bool keep_first, bool keep_last, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Marks, position by position, the values that repeat.

## Parameters

| Parameter | Meaning |
|---|---|
| `keep_first` | True (the default) leaves the first appearance of a repeated value unmarked. |
| `keep_last` | True leaves the last appearance unmarked (default false). |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells come back missing. |

## Returns

A new `Slot` of true and false with the length of the slot.

## Errors

Raises `pluss::Error` when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

By default the first appearance is not marked and later ones are.

<!-- example: scribble/reference/slot/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.duplicated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 2

The switches: keep the first unmarked, the last unmarked, or mark every appearance.

<!-- example: scribble/reference/slot/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << "keep first\n" << data.duplicated(true, false) << "\n";
  std::cout << "keep last\n" << data.duplicated(false, true) << "\n";
  std::cout << "keep neither\n" << data.duplicated(false, false) << "\n";
  return 0;
}
```

Output

```text
keep first
0  false
1  false
2  false
3  true
4  false
ptype: Series

keep last
0  true
1  false
2  false
3  false
4  false
ptype: Series

keep neither
0  true
1  false
2  false
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 3

Filter with the reverse of the marks to keep one of each.

<!-- example: scribble/reference/slot/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  const auto marks = data.duplicated();
  std::cout << data.filter(marks.as_series().logical_not()) << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  pear
3  kiwi
ptype: Note
```
<!-- /example -->

### Example 4

A mixed slot is checked one kind at a time.

<!-- example: scribble/reference/slot/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.0, "fig", 1.0, "fig", 2.0});
  std::cout << mixed.duplicated(true, false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  true
3  NULL
4  false
ptype: Series
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/duplicated_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.duplicated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`repeated`](repeated.md): every value that occurs more than once
- [`distinct`](distinct.md): each value once
- [`freq`](freq.md): counts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtype.html">
    <span class="label">Previous</span>
    <span class="title">dtype</span>
  </a>
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>
