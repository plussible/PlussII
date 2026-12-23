<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d605f1827765 -->

# Axel::fillnull

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::Axel::fillnull(double value) const
template <std::integral T> pluss::scribble::Axel pluss::scribble::Axel::fillnull(T value) const
pluss::scribble::Axel pluss::scribble::Axel::fillnull(const pluss::mic::FillValue& value) const
pluss::scribble::Axel pluss::scribble::Axel::fillnull(std::string_view value) const
pluss::scribble::Axel pluss::scribble::Axel::fillnull(const char* value) const
pluss::scribble::Axel pluss::scribble::Axel::fillnull(const pluss::Timeline& value) const
pluss::scribble::Axel pluss::scribble::Axel::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value with a value, in each track that can hold it: a number goes into numeric tracks, text into text tracks, a timeline value into time tracks and a duration into duration tracks. NaN and infinity are values, not missing cells, and are left alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number (`double` or any integer), `std::string_view` or a string literal, `pluss::Timeline`, `pluss::Duration`, or a `pluss::mic::FillValue` holding one of them. A track of another type is left as it is. |

## Returns

An `Axel` of the same depth and tracks with the gaps filled.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- `double`
- integer
- `FillValue`
- `std::string_view`
- string literal
- `pluss::Timeline`
- `pluss::Duration`
- undefined axel

### Example 1

A number (`double`) fills the numeric tracks.

<!-- example: scribble/reference/axel/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(0.5).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 5      | [0.5, 9, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 2

A whole number fills them too.

<!-- example: scribble/reference/axel/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(0).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 5      | [0, 9, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 3

A `pluss::mic::FillValue` holding a number.

<!-- example: scribble/reference/axel/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 9.0, 4.0, 9.0, 5.0}), pluss::make_series({false, true, true, false, true}))}}),
      Registry({{"score", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1.0)).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=5
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 5      | [-1, 9, 4, ..., 5]
========================================================================================================================
```
<!-- /example -->

### Example 4

Text (`std::string_view`) fills the text tracks and leaves the numbers as they are.

<!-- example: scribble/reference/axel/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Slot(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(std::string_view("unknown")).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, unknown, Ho]
score | Series | 3      | [3, NULL, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

A string literal reads as text.

<!-- example: scribble/reference/axel/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra", "", "Ho"}), pluss::make_series({true, false, true}))}, {"score", Slot(pluss::make_series({3.0, 9.0, 4.0}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull("unknown").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, unknown, Ho]
score | Series | 3      | [3, NULL, 4]
========================================================================================================================
```
<!-- /example -->

### Example 6

A `pluss::Timeline` fills the time tracks.

<!-- example: scribble/reference/axel/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2025-01-01T00:00:00Z", "2025-02-01T00:00:00Z", "2025-03-01T00:00:00Z"}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::make_timeline({"2000-01-01T00:00:00Z"})).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Timeline | 3      | [2025-01-01, 2000-01-01, 2025-03-01]
========================================================================================================================
```
<!-- /example -->

### Example 7

A `pluss::Duration` fills the duration tracks.

<!-- example: scribble/reference/axel/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"took", Slot(pluss::duration::seconds(std::vector<std::int64_t>{30, 0, 90}), pluss::make_series({true, false, true}))}}),
  });
  std::cout << data.fillnull(pluss::duration::seconds(std::vector<std::int64_t>{60})).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
took  | Duration | 3      | [PT30S, PT1M, PT1M30S]
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fillnull(0.0).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): copy the value before
- [`bfill`](bfill.md): copy the value after
- [`dropnull`](dropnull.md): remove the states with gaps
- [`isnull`](isnull.md): mark the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
