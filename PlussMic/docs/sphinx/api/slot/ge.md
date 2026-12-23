<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09ac5a5867c9 -->

# Slot::ge

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::ge(double other) const
pluss::scribble::Slot pluss::scribble::Slot::ge(std::string_view other) const
pluss::scribble::Slot pluss::scribble::Slot::ge(const pluss::scribble::Slot& other) const
pluss::scribble::Slot pluss::scribble::Slot::ge(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::ge(const pluss::scribble::Slot& other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Slot pluss::scribble::Slot::ge(std::string_view other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Tests, at every position, whether the value is greater than or equal to `other` and gives a true or false for each. Use the result as a filter or count it. `ge` is also what the `>=` operator calls. A position that is null on either side is null in the result, not false. Numbers are compared as numbers, text as text (in dictionary order for the ordering comparisons), and times and durations as times and durations; a text literal given to a time column is read as a time. Text that reads as a number (such as "3") is compared as that number, and text that is not a number is never equal to one, so `eq` is false and `ne` is true there. Values of different kinds have no order, so comparing a number slot with a text slot raises an error. A slot that mixes numbers and text is refused unless you name the cells to compare: `pluss::scribble::Policy::series_only` compares the number cells, `pluss::scribble::Policy::note_only` the text cells, and the other cells come back null.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What each value is compared with: a number, a text value (also a time literal for a time slot), or a slot of the same length compared position by position. |
| `kinds` | Which cells of a mixed slot are compared: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. The other cells are null in the result. |

## Returns

A new `Slot` of true and false values with the length of the slot. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, when a number slot is compared with a text slot, and when a side has no value because it was declared without one. It also raises when a slot mixes numbers and text and no `Policy` names the cells to compare.

## Practical Examples

### Example 1

A number compared with every value.

<!-- example: scribble/reference/slot/ge_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  std::cout << data.ge(5.0).tabelize().to_string() << "\n";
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

### Example 2

Two slots compare position by position.

<!-- example: scribble/reference/slot/ge_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Slot(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.ge(other).tabelize().to_string() << "\n";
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

Text is compared as text. The ordering is dictionary order.

<!-- example: scribble/reference/slot/ge_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.ge("fig").tabelize().to_string() << "\n";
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

### Example 4

A time column compares with a time written as text.

<!-- example: scribble/reference/slot/ge_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.ge("2025-06-15").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 5

A null on either side gives a null; the other positions are decided.

<!-- example: scribble/reference/slot/ge_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.ge(5.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 6

An error: a number stream and a text stream have no order.

<!-- example: scribble/reference/slot/ge_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto numbers = Slot(pluss::make_series({1.0, 2.0}));
  const auto words = Slot(pluss::make_note({"a", "b"}));
  try {
    std::cout << numbers.ge(words).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: Slot::compare: operands must have the same payload kind
```
<!-- /example -->

### Example 7

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/ge_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.ge(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: Slot::compare: positional alignment requires identical lengths
```
<!-- /example -->

### Example 8

`Policy::series_only` compares the number cells of a mixed slot; the text cells come back null.

<!-- example: scribble/reference/slot/ge_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.ge(5.0, pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  true
3  NULL
ptype: Series
```
<!-- /example -->

### Example 9

`Policy::note_only` compares the text cells; the number cells come back null.

<!-- example: scribble/reference/slot/ge_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.ge("fig", pluss::scribble::Policy::note_only).tabelize().to_string() << "\n";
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

### Example 10

A mixed slot without a choice of cells is refused.

<!-- example: scribble/reference/slot/ge_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  try {
    std::cout << mixed.ge(5.0).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: Slot::compare: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`eq`](eq.md): equal
- [`ne`](ne.md): not equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`compare`](compare.md): one method for any of the six comparisons
- [`land`](land.md): combines two true/false results

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_shelf.html">
    <span class="label">Previous</span>
    <span class="title">from_shelf</span>
  </a>
  <a class="next-link" href="group.html">
    <span class="label">Next</span>
    <span class="title">group</span>
  </a>
</div>
