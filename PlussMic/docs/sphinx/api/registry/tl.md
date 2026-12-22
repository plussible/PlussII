<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e5feb428e0ec -->

# Registry::tl

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryTimelineAccessor pluss::scribble::Registry::tl() const
```

## What It Does

Starts the reading of points in time: calendar parts, weekday, rounding, time zones and formatting, applied to every track. Every track must hold points in time. The methods of the accessor are listed in its own reference.

## Parameters

None.

## Returns

A `RegistryTimelineAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Calendar parts of every track, which must hold points in time.

<!-- example: scribble/reference/registry/tl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"when", Slot(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().year() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Series | 2      | [2024, 2023]
========================================================================================================================
```
<!-- /example -->

### Example 2

The month.

<!-- example: scribble/reference/registry/tl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"when", Slot(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().month() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Series | 2      | [5, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

Weekday names.

<!-- example: scribble/reference/registry/tl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({{"when", Slot(pluss::make_note({"2024-05-01", "2023-01-02"}))}}).cast().timeline();
  std::cout << data.tl().weekday_name() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
when  | Note  | 2      | [Wednesday, Monday]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a track that is not a point in time.

<!-- example: scribble/reference/registry/tl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({" Accra ", "tema"}))},
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << data.tl().year() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Slot::tl: slot kind must be Timeline
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tl_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.tl().year() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tl: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`cast`](cast.md): turn text into points in time
- [`tracks`](tracks.md): select tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="title_.html">
    <span class="label">Previous</span>
    <span class="title">title_</span>
  </a>
  <a class="next-link" href="to_json.html">
    <span class="label">Next</span>
    <span class="title">to_json</span>
  </a>
</div>
