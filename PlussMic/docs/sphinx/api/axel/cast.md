<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 830b0f250fea -->

# Axel::cast

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::AxelCastAccessor pluss::scribble::Axel::cast() const
pluss::scribble::AxelCastAccessor pluss::scribble::Axel::cast(const pluss::table::ShelfCastOptions& options) const
```

## What It Does

Returns the accessor that reads the values of every registry as another kind: numbers, text, timeline or duration. The accessor is told the target by a method (`series()`, `note()`, `timeline()`, `duration()`). With `ShelfCastOptions` it also says how a number is read and what to do with a value that cannot be read.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | A `pluss::table::ShelfCastOptions`: `series_dtype` (the number type to read into), `format` (the text pattern for time) and `invalid` (`Raise`, the default, or `Null` to make an unreadable date or duration missing; text that is not a number is always made missing). |

## Returns

An `AxelCastAccessor`.

## Errors

Raises `pluss::Error` when the axel was declared without a value. The accessor methods raise when a date or a duration cannot be read and `invalid` is `Raise`.

## Practical Examples

Every overload and option below appears in at least one example:

- Without options
- With options
- Each of the four targets
- `ParseInvalid::Null`
- Unreadable text
- Undefined axel

### Example 1

Read text as numbers.

<!-- example: scribble/reference/axel/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "2.5"}))}}),
      Registry({{"a", Slot(pluss::make_note({"4", "8"}))}}),
  });
  std::cout << data.cast().series().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, 2.5]
========================================================================================================================
```
<!-- /example -->

### Example 2

Read numbers as text.

<!-- example: scribble/reference/axel/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"v", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.cast().note().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Note  | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

Unreadable text becomes missing; it never raises.

<!-- example: scribble/reference/axel/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "pear"}))}}),
  });
  std::cout << data.cast().series().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 2      | [1, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

Options: the number type.

<!-- example: scribble/reference/axel/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Float32;
  std::cout << data.cast(options).series().registry(0).dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<float32>
ptype: Note
```
<!-- /example -->

### Example 5

Whole numbers read as nanosecond durations.

<!-- example: scribble/reference/axel/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_series(std::vector<std::int64_t>{1000000000, 5000000000}))}}),
  });
  std::cout << data.cast().duration().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
ns    | Duration | 2      | [PT1S, PT5S]
========================================================================================================================
```
<!-- /example -->

### Example 6

Options: an unreadable date becomes missing.

<!-- example: scribble/reference/axel/cast_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"soon", "2024-03-01T00:00:00Z"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).timeline().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
d     | Timeline | 2      | [NULL, 2024-03-01]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: text that is not a date, with the default `Raise`.

<!-- example: scribble/reference/axel/cast_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"soon"}))}}),
  });
  try {
    std::cout << data.cast().timeline().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Axel::cast(Timeline): moment: failed to parse datetime
```
<!-- /example -->

### Example 8

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/cast_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.cast().note().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="concat_depth.html">
    <span class="label">Next</span>
    <span class="title">concat_depth</span>
  </a>
</div>
