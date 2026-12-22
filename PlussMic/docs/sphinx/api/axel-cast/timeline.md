<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c82a2a3eebc7 -->

# AxelCastAccessor::timeline

[Back to AxelCastAccessor API Reference](../../axel_cast_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelCastAccessor::timeline() const
```

## What It Does

Reads the values of every track as points in time. Text is parsed as dates; the `format` option names the pattern.

## Parameters

None.

## Returns

An `Axel` of timeline tracks.

## Errors

Raises `pluss::Error` when a value cannot be read and `invalid` is `Raise`, and when the axel was declared without a value.

## Practical Examples

### Example 1

ISO text as times.

<!-- example: scribble/reference/axel_cast/timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"2024-01-31T09:15:30Z", "2024-02-29T00:00:00Z"}))}}),
  });
  std::cout << data.cast().timeline().registry(0) << "\n";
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
d     | Timeline | 2      | [2024-01-31 09:15:30, 2024-02-29]
========================================================================================================================
```
<!-- /example -->

### Example 2

Unreadable text becomes missing with `invalid = Null`.

<!-- example: scribble/reference/axel_cast/timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"2024-01-31T09:15:30Z", "soon"}))}}),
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
d     | Timeline | 2      | [2024-01-31 09:15:30, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

A `format` for text that is not ISO.

<!-- example: scribble/reference/axel_cast/timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"d", Slot(pluss::make_note({"31/01/2024"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
d     | Timeline | 1      | [2024-01-31]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: unreadable text with the default `Raise`.

<!-- example: scribble/reference/axel_cast/timeline_4.cpp -->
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
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Axel::cast(Timeline): moment: failed to parse datetime
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_cast/timeline_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.cast().timeline().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="series.html">
    <span class="label">Previous</span>
    <span class="title">series</span>
  </a>
</div>
