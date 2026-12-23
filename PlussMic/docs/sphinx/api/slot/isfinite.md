<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 04a799d06195 -->

# Slot::isfinite

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::isfinite() const
pluss::scribble::Slot pluss::scribble::Slot::isfinite(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Marks, at every position, whether the value is an ordinary number: not NaN, not an infinity and not missing. Use it to find the values that are safe to use in arithmetic. Unlike `isnan` and `isinf`, which answer false for text, `isfinite` is only defined for numbers and raises for text, times and durations. A slot that mixes numbers with other cells is refused unless `pluss::scribble::Policy::series_only` names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot are tested: `pluss::scribble::Policy::series_only` for the numbers. The other cells are null in the result. |

## Returns

A new `Slot` of true and false values with the length of the slot. With a `Policy`, the cells it leaves out are null.

## Errors

Raises `pluss::Error` when the slot holds text, times or durations, and when the slot was declared without a value. It also raises when a slot mixes numbers with other cells and no `Policy` names the number cells.

## Practical Examples

### Example 1

Only the ordinary numbers are finite: NaN, both infinities and the missing value are not.

<!-- example: scribble/reference/slot/isfinite_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isfinite().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
4  false
5  true
ptype: Series
```
<!-- /example -->

### Example 2

A stream with only ordinary numbers is finite everywhere.

<!-- example: scribble/reference/slot/isfinite_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.5, -3.0}));
  std::cout << data.isfinite().tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 3

Combined with a comparison, it keeps only usable numbers. The missing position stays missing, because there is nothing to compare.

<!-- example: scribble/reference/slot/isfinite_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  const auto usable = data.isfinite();
  std::cout << usable.land(data.gt(0.0)).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
4  NULL
5  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no numbers to test.

<!-- example: scribble/reference/slot/isfinite_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.isfinite().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isfinite: Slot::isfinite: every non-null cell must be numeric Series
```
<!-- /example -->

### Example 5

`Policy::series_only` tests the number cells of a mixed slot; the other cells come back null.

<!-- example: scribble/reference/slot/isfinite_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.isfinite(pluss::scribble::Policy::series_only).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  NULL
2  false
3  false
4  false
5  true
ptype: Series
```
<!-- /example -->

### Example 6

A mixed slot without a choice of cells is refused.

<!-- example: scribble/reference/slot/isfinite_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({1.5, "pear", 9.0});
  try {
    std::cout << mixed.isfinite().tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isfinite: Slot::isfinite: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`dropinf`](dropinf.md): remove the infinities
- [`fillinvalid`](fillinvalid.md): replace missing, NaN and infinite values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>
