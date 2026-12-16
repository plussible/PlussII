<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 978faef47151 -->

# Slot::dropneginf

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::dropneginf() const
```

## What It Does

Removes every position whose value is negative infinity. Positive infinity, NaN and missing values stay. The result is shorter, so it no longer lines up position by position with the original; filter with the true/false results instead when you need to keep the length.

## Parameters

None.

## Returns

A new `Slot` without the matching positions, in the original order and numbered again from 0. The name is kept.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Six positions; the ones that match are removed and the others keep their order and are numbered again from 0.

<!-- example: scribble/reference/slot/dropneginf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.dropneginf().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  inf
3  NULL
4  6
ptype: Series
```
<!-- /example -->

### Example 2

Text and times drop the same way.

<!-- example: scribble/reference/slot/dropneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.dropneginf().tabelize().to_string() << "\n";
  std::cout << times.dropneginf().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  NULL
2  fig
3  NULL
ptype: Note
0  2025-01-01
1  NULL
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 3

Nothing to remove gives the same values back.

<!-- example: scribble/reference/slot/dropneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.dropneginf().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 4

A slot that mixes kinds drops cell by cell; the cells that stay keep their kinds.

<!-- example: scribble/reference/slot/dropneginf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.dropneginf();
  return 0;
}
```

Output

```text
0  1.5
1  pear
2  NaN
3  inf
4  NULL
5  9
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 5

An error: a slot declared without a value has nothing to drop from.

<!-- example: scribble/reference/slot/dropneginf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.dropneginf().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dropneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropneginf: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isneginf`](isneginf.md): the per-position test
- [`dropnull`](dropnull.md): another way to remove
- [`dropnan`](dropnan.md): another way to remove
- [`dropinf`](dropinf.md): another way to remove
- [`dropposinf`](dropposinf.md): another way to remove
- [`fillnull`](fillnull.md): fill instead of removing

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropnan.html">
    <span class="label">Previous</span>
    <span class="title">dropnan</span>
  </a>
  <a class="next-link" href="dropnull.html">
    <span class="label">Next</span>
    <span class="title">dropnull</span>
  </a>
</div>
