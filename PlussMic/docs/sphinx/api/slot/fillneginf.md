<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b44dc0c6532 -->

# Slot::fillneginf

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::fillneginf(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces negative infinity with a number and returns the result. Positive infinity, NaN and missing values are left alone. Use it with `fillposinf` when the two infinities need different values; `fillinf` replaces both with the same one.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The number that replaces each match: any C++ number type, or a series that holds exactly one number. Text, times and durations are refused. |

## Returns

A new `Slot` of the same length. Positions that do not match, including missing ones, are unchanged.

## Errors

Raises `pluss::Error` when `value` is text, a time or a duration, when a series fill does not hold exactly one number, and when the slot was declared without a value.

## Practical Examples

### Example 1

Six positions; only the matching values change, and the missing position stays missing.

<!-- example: scribble/reference/slot/fillneginf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillneginf(0.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  inf
3  0
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 2

A series that holds one number is a fill too, and so is any C++ number type.

<!-- example: scribble/reference/slot/fillneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Slot(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  const float level = 0.5f;
  std::cout << data.fillneginf(pluss::make_series(100.0)).tabelize().to_string() << "\n";
  std::cout << data.fillneginf(level).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  inf
3  100
4  NULL
5  6
ptype: Series
0  1
1  NaN
2  inf
3  0.5
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 3

Nothing to replace gives the same values back; text is returned unchanged too.

<!-- example: scribble/reference/slot/fillneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0}));
  const auto words = Slot(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << data.fillneginf(0.0).tabelize().to_string() << "\n";
  std::cout << words.fillneginf(0.0).tabelize().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
0  apple
1  NULL
2  fig
3  NULL
ptype: Note
```
<!-- /example -->

### Example 4

A slot that mixes kinds is filled cell by cell; text cells stay as they are.

<!-- example: scribble/reference/slot/fillneginf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::scribble::Slot;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto mixed = Slot::mix({1.5, "pear", nan, inf, pluss::series::null, 9.0});
  std::cout << mixed.fillneginf(0.0);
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

An error: the fill must be a number.

<!-- example: scribble/reference/slot/fillneginf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillneginf("none").tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillneginf: Slot::fillneginf: this fill needs a number, not text
```
<!-- /example -->

### Example 6

An error: a series fill must hold exactly one number.

<!-- example: scribble/reference/slot/fillneginf_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillneginf(pluss::make_series({1.0, 2.0})).tabelize().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillneginf: fill value: a Series fill must hold exactly one value (it has 2)
```
<!-- /example -->

## See Also

- [`isneginf`](isneginf.md): find them first
- [`nneginf`](nneginf.md): count them
- [`fillnull`](fillnull.md): replace missing values
- [`fillposinf`](fillposinf.md): only +infinity
- [`fillinf`](fillinf.md): both infinities
- [`dropneginf`](dropneginf.md): remove -infinity positions instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnan.html">
    <span class="label">Previous</span>
    <span class="title">fillnan</span>
  </a>
  <a class="next-link" href="fillnull.html">
    <span class="label">Next</span>
    <span class="title">fillnull</span>
  </a>
</div>
