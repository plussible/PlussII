<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 387b025f1367 -->

# Slot::compare

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::compare(double other, pluss::table::ShelfBinaryCompareOp op) const
pluss::scribble::Slot pluss::scribble::Slot::compare(std::string_view other, pluss::table::ShelfBinaryCompareOp op) const
pluss::scribble::Slot pluss::scribble::Slot::compare(const pluss::scribble::Slot& other, pluss::table::ShelfBinaryCompareOp op) const
pluss::scribble::Slot pluss::scribble::Slot::compare(double other, pluss::table::ShelfBinaryCompareOp op, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::compare(const pluss::scribble::Slot& other, pluss::table::ShelfBinaryCompareOp op, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::compare(std::string_view other, pluss::table::ShelfBinaryCompareOp op, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Compares every value with `other` using the comparison `op` and gives a true or false for each. `eq`, `ne`, `lt`, `le`, `gt` and `ge` are this method with the comparison already chosen; call `compare` when the comparison is only known at run time. The rules for text, times, kinds and nulls are the ones those methods follow.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What each value is compared with: a number, a text value (also a time literal for a time slot), or a slot of the same length compared position by position. |
| `op` | The comparison: `Eq`, `Ne`, `Lt`, `Le`, `Gt` or `Ge`, from `pluss::table::ShelfBinaryCompareOp`. |
| `kinds` | Which cells of a mixed slot are compared: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. The other cells are null in the result. |

## Returns

A new `Slot` of true and false values with the length of the slot. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when an ordering comparison meets a number slot and a text slot, and when a side has no value because it was declared without one. It also raises when a slot mixes numbers and text and no `Policy` names the cells to compare.

## Practical Examples

### Example 1

Every one of the six comparisons, chosen by a value: `Eq`, `Ne`, `Lt`, `Le`, `Gt` and `Ge`.

<!-- example: scribble/reference/slot/compare_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const std::vector<std::pair<std::string, pluss::table::ShelfBinaryCompareOp>> ops = {{"Eq", pluss::table::ShelfBinaryCompareOp::Eq}, {"Ne", pluss::table::ShelfBinaryCompareOp::Ne}, {"Lt", pluss::table::ShelfBinaryCompareOp::Lt}, {"Le", pluss::table::ShelfBinaryCompareOp::Le}, {"Gt", pluss::table::ShelfBinaryCompareOp::Gt}, {"Ge", pluss::table::ShelfBinaryCompareOp::Ge}};
  for (const auto& [name, op] : ops) {
    std::cout << name << ": " << data.compare(5.0, op).tabelize().to_string() << "\n";
  }
  return 0;
}
```

Output

```text
Eq: 0  false
1  true
2  false
3  true
ptype: Series
Ne: 0  true
1  false
2  true
3  false
ptype: Series
Lt: 0  true
1  false
2  false
3  false
ptype: Series
Le: 0  true
1  true
2  false
3  true
ptype: Series
Gt: 0  false
1  false
2  true
3  false
ptype: Series
Ge: 0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 2

Two slots compare position by position.

<!-- example: scribble/reference/slot/compare_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Slot(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.compare(other, pluss::table::ShelfBinaryCompareOp::Ge).tabelize().to_string() << "\n";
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

### Example 3

Text is compared as text, in dictionary order.

<!-- example: scribble/reference/slot/compare_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.compare("g", pluss::table::ShelfBinaryCompareOp::Lt).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 4

Choosing the operation at run time is what `compare` is for.

<!-- example: scribble/reference/slot/compare_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const bool want_strict = true;
  const auto op = want_strict ? pluss::table::ShelfBinaryCompareOp::Gt : pluss::table::ShelfBinaryCompareOp::Ge;
  std::cout << data.compare(5.0, op).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 5

An error: the two sizes must have the same length.

<!-- example: scribble/reference/slot/compare_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.compare(shorter, pluss::table::ShelfBinaryCompareOp::Lt).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
compare: Slot::compare: positional alignment requires identical lengths
```
<!-- /example -->

### Example 6

`Policy::series_only` compares the number cells of a mixed slot.

<!-- example: scribble/reference/slot/compare_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.compare(5.0, pluss::table::ShelfBinaryCompareOp::Lt, pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  NULL
2  false
3  NULL
ptype: Series
```
<!-- /example -->

### Example 7

`Policy::note_only` compares the text cells of a mixed slot.

<!-- example: scribble/reference/slot/compare_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.compare("fig", pluss::table::ShelfBinaryCompareOp::Ge, pluss::scribble::Policy::note_only).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  true
2  NULL
3  true
ptype: Series
```
<!-- /example -->

## See Also

- [`eq`](eq.md): equal
- [`ne`](ne.md): not equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`ge`](ge.md): greater than or equal
- [`between`](between.md): inside a range

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clip.html">
    <span class="label">Previous</span>
    <span class="title">clip</span>
  </a>
  <a class="next-link" href="concat.html">
    <span class="label">Next</span>
    <span class="title">concat</span>
  </a>
</div>
