<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76bbf6c7547f -->

# Registry::cast

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryCastAccessor pluss::scribble::Registry::cast() const
RegistryCastAccessor pluss::scribble::Registry::cast(const pluss::table::ShelfCastOptions& options) const
```

## What It Does

Starts a conversion of the tracks to another kind of value. `cast()` gives an accessor on which you choose the target: numbers, text, points in time or lengths of time. The accessor's methods are listed in its own reference.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Conversion settings: `series_dtype`, `format` and `invalid` (`Raise` or `Null`). |

## Returns

A `RegistryCastAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Every track to numbers, through the accessor.

<!-- example: scribble/reference/registry/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1", "2.5"}))},
  });
  std::cout << data.cast().series() << "\n";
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
a     | Series | 2      | [1, 2.5]
========================================================================================================================
```
<!-- /example -->

### Example 2

With options for the conversion.

<!-- example: scribble/reference/registry/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1", "x"}))},
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series() << "\n";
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
a     | Series | 2      | [1, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

Only some tracks are cast through `tracks`.

<!-- example: scribble/reference/registry/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"1"}))},
      {"b", Slot(pluss::make_note({"2"}))},
  });
  std::cout << data.tracks({"a"}).cast().series() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=1
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 1      | [1]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a text that is not a date raises.

<!-- example: scribble/reference/registry/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_note({"x"}))},
  });
  try {
    std::cout << data.cast().timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: moment: failed to parse datetime
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): select tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cache_stats.html">
    <span class="label">Previous</span>
    <span class="title">cache_stats</span>
  </a>
  <a class="next-link" href="clean.html">
    <span class="label">Next</span>
    <span class="title">clean</span>
  </a>
</div>
