<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 62007c89dc6c -->

# Axel::fillneginf

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::fillneginf(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces negative infinity with one number, in every numeric track of every registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement, a `pluss::mic::FillValue` holding a number. |

## Returns

An `Axel` of the same depth and tracks with the values replaced.

## Errors

Raises `pluss::Error` when the replacement is not a number, and when the axel was declared without a value.

## Practical Examples

### Example 1

Replace negative infinity with a number.

<!-- example: scribble/reference/axel/fillneginf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Slot(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.fillneginf(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 5      | [0, NaN, inf, ..., NULL]
visits | Series | 5      | [10, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 2

The replacement can be negative or fractional.

<!-- example: scribble/reference/axel/fillneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Slot(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  std::cout << data.fillneginf(pluss::mic::FillValue(-1.5)).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=5
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 5      | [-1.5, NaN, inf, ..., NULL]
visits | Series | 5      | [10, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

A track that is text is left as it is.

<!-- example: scribble/reference/axel/fillneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "Tema"}))}, {"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.fillneginf(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 2      | [Accra, Tema]
score | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the replacement must be a number.

<!-- example: scribble/reference/axel/fillneginf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({-std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 3.0, 5.0}), pluss::make_series({true, true, true, true, false}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0, 5.0}), pluss::make_series({true, false, true, true, true}))}, {"visits", Slot(pluss::make_series({60.0, 70.0, 80.0, 90.0, 100.0}))}}),
  });
  try {
    std::cout << data.fillneginf(pluss::mic::FillValue("n/a")).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillneginf: Axel::fillneginf: this fill needs a number, not text
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/fillneginf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fillneginf(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillneginf: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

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
