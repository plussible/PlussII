<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a0012daf9957 -->

# Slot::isnull

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::isnull() const
```

## What It Does

Marks, at every position, whether the value is missing (null). Use it to find the gaps before deciding to drop or fill them, or as a filter. A NaN or an infinity is a value, not a missing value, so it is not null here; `isnan`, `isinf` and `isfinite` look for those. Numbers, text, times and durations are all judged the same way. Each cell of a slot that mixes kinds is judged on its own.

## Parameters

None.

## Returns

A new `Slot` of true and false values with the length of the slot. The result has no nulls.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Six positions: a normal number, a NaN, the two infinities, a missing value and another number.

<!-- example: scribble/reference/slot/isnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isnull().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  true
5  false
ptype: Series
```
<!-- /example -->

### Example 2

Text and times have gaps too, and are judged the same way.

<!-- example: scribble/reference/slot/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.isnull().tabelize().to_string() << "\n";
  std::cout << times.isnull().tabelize().to_string() << "\n";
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
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 3

A slot that mixes kinds is judged cell by cell, so no `Policy` is needed.

<!-- example: scribble/reference/slot/isnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.isnull().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  true
5  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value has nothing to test.

<!-- example: scribble/reference/slot/isnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.isnull().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`isfinite`](isfinite.md): ordinary numbers only
- [`nnull`](nnull.md): how many are missing
- [`dropnull`](dropnull.md): remove the missing positions
- [`fillnull`](fillnull.md): fill the missing positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isneginf.html">
    <span class="label">Previous</span>
    <span class="title">isneginf</span>
  </a>
  <a class="next-link" href="isposinf.html">
    <span class="label">Next</span>
    <span class="title">isposinf</span>
  </a>
</div>
