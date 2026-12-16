<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 69a82712cfed -->

# Slot::notnan

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::notnan() const
```

## What It Does

Marks, at every position, whether the value is not a NaN: the opposite of `isnan`. A missing value, an infinity, text, a time and a duration are all "not a NaN" and give true. Each cell of a slot that mixes kinds is judged on its own.

## Parameters

None.

## Returns

A new `Slot` of true and false values with the length of the slot. The result has no nulls.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Six positions: a normal number, a NaN, the two infinities, a missing value and another number.

<!-- example: scribble/reference/slot/notnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.notnan().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  true
3  true
4  true
5  true
ptype: Series
```
<!-- /example -->

### Example 2

Text and times have gaps too, and are judged the same way.

<!-- example: scribble/reference/slot/notnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Slot(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.notnan().tabelize().to_string() << "\n";
  std::cout << times.notnan().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  true
ptype: Series
0  true
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 3

A slot that mixes kinds is judged cell by cell, so no `Policy` is needed.

<!-- example: scribble/reference/slot/notnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.notnan().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  true
4  true
5  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot declared without a value has nothing to test.

<!-- example: scribble/reference/slot/notnan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  Slot nothing;
  try {
    std::cout << nothing.notnan().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "notnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
notnan: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`isfinite`](isfinite.md): ordinary numbers only
- [`nnan`](nnan.md): how many are NaN
- [`dropnan`](dropnan.md): remove the NaN positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notinf.html">
    <span class="label">Previous</span>
    <span class="title">notinf</span>
  </a>
  <a class="next-link" href="notnull.html">
    <span class="label">Next</span>
    <span class="title">notnull</span>
  </a>
</div>
