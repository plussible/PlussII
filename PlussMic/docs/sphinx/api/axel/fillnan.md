<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9b504f0a5266 -->

# Axel::fillnan

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::fillnan(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces every NaN with one number, in every numeric track of every registry.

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

Replace the NaN values with a number.

<!-- example: scribble/reference/axel/fillnan_1.cpp -->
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
  std::cout << data.fillnan(pluss::mic::FillValue(0.0)).registry(0) << "\n";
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
score  | Series | 5      | [-inf, 0, inf, ..., NULL]
visits | Series | 5      | [10, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 2

The replacement can be negative or fractional.

<!-- example: scribble/reference/axel/fillnan_2.cpp -->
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
  std::cout << data.fillnan(pluss::mic::FillValue(-1.5)).registry(0) << "\n";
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
score  | Series | 5      | [-inf, -1.5, inf, ..., NULL]
visits | Series | 5      | [10, 20, 30, ..., 50]
========================================================================================================================
```
<!-- /example -->

### Example 3

A track that is text is left as it is.

<!-- example: scribble/reference/axel/fillnan_3.cpp -->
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
  std::cout << data.fillnan(pluss::mic::FillValue(0.0)).registry(0) << "\n";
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

<!-- example: scribble/reference/axel/fillnan_4.cpp -->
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
    std::cout << data.fillnan(pluss::mic::FillValue("n/a")).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnan: Axel::fillnan: this fill needs a number, not text
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/fillnan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fillnan(pluss::mic::FillValue(0.0)).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnan: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): a neighbour
- [`isnan`](isnan.md): a neighbour
- [`isinf`](isinf.md): a neighbour
- [`invalid`](invalid.md): a neighbour
- [`dropnull`](dropnull.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillinvalid.html">
    <span class="label">Previous</span>
    <span class="title">fillinvalid</span>
  </a>
  <a class="next-link" href="fillneginf.html">
    <span class="label">Next</span>
    <span class="title">fillneginf</span>
  </a>
</div>
