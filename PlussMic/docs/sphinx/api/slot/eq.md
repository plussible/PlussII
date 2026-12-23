<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aed854850909 -->

# Slot::eq

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::eq(double other) const
pluss::scribble::Slot pluss::scribble::Slot::eq(std::string_view other) const
pluss::scribble::Slot pluss::scribble::Slot::eq(const pluss::scribble::Slot& other) const
```

## What It Does

Tests, at every position, whether the value is equal to `other` and gives a true or false for each. Use the result as a filter or count it. `eq` is also what the `==` operator calls. A position that is null on either side is null in the result, not false. Numbers are compared as numbers, text as text (in dictionary order for the ordering comparisons), and times and durations as times and durations; a text literal given to a time column is read as a time. Text that reads as a number (such as "3") is compared as that number, and text that is not a number is never equal to one, so `eq` is false and `ne` is true there. Values of different kinds are never equal: comparing a number slot with a text slot gives false everywhere for `eq` and true everywhere for `ne`. A slot that mixes numbers and text can be compared directly: a cell of the other kind is simply not equal.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | What each value is compared with: a number, a text value (also a time literal for a time slot), or a slot of the same length compared position by position. |

## Returns

A new `Slot` of true and false values with the length of the slot. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a slot of a different length, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

A number compared with every value.

<!-- example: scribble/reference/slot/eq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  std::cout << data.eq(5.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 2

Two slots compare position by position.

<!-- example: scribble/reference/slot/eq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto other = Slot(pluss::make_series({2.0, 5.0, 3.0, 5.0}));
  std::cout << data.eq(other).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 3

Text is compared as text.

<!-- example: scribble/reference/slot/eq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "pear", "fig", "pear"}));
  std::cout << data.eq("pear").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 4

A time column compares with a time written as text.

<!-- example: scribble/reference/slot/eq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.eq("2025-06-15").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 5

A null on either side gives a null; the other positions are decided.

<!-- example: scribble/reference/slot/eq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.eq(5.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 6

Text that reads as a number is compared as that number; other text is never equal to a number.

<!-- example: scribble/reference/slot/eq_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"apple", "3", "fig"}));
  std::cout << data.eq(3.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 7

Values of different kinds are not equal, which is not an error.

<!-- example: scribble/reference/slot/eq_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto numbers = Slot(pluss::make_series({1.0, 2.0}));
  const auto words = Slot(pluss::make_note({"a", "b"}));
  std::cout << numbers.eq(words).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
ptype: Series
```
<!-- /example -->

### Example 8

A slot that mixes numbers and text is compared cell by cell; a cell of the other kind is not equal.

<!-- example: scribble/reference/slot/eq_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0, "fig"});
  std::cout << mixed.eq("pear").tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  false
ptype: Series
```
<!-- /example -->

### Example 9

An error: the two slots must have the same length.

<!-- example: scribble/reference/slot/eq_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto shorter = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.eq(shorter).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "eq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
eq: Slot::compare: positional alignment requires identical lengths
```
<!-- /example -->

## See Also

- [`ne`](ne.md): not equal
- [`lt`](lt.md): less than
- [`le`](le.md): less than or equal
- [`gt`](gt.md): greater than
- [`ge`](ge.md): greater than or equal
- [`compare`](compare.md): one method for any of the six comparisons
- [`land`](land.md): combines two true/false results

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="exp.html">
    <span class="label">Next</span>
    <span class="title">exp</span>
  </a>
</div>
