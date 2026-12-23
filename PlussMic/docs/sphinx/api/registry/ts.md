<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d51923ea8edf -->

# Registry::ts

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryTimeSeriesAccessor pluss::scribble::Registry::ts() const
RegistryTimeSeriesAccessor pluss::scribble::Registry::ts(const RegistryTsOptions& options) const
```

## What It Does

Starts time-series work on the numeric tracks: differences, lags, returns, rolling windows and more. The methods of the accessor are listed in its own reference.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `axis` names the track that holds the time axis, `group` the track to group by, `anchor` the track that anchors the states and `kinds` how a track of mixed kinds is read. |

## Returns

A `RegistryTimeSeriesAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Differences between neighbouring states; tracks that are not numbers are left out.

<!-- example: scribble/reference/registry/ts_1.cpp -->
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
  std::cout << data.ts().diff() << "\n";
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
v     | Series | 2      | [NULL, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Shift states down by a number of positions.

<!-- example: scribble/reference/registry/ts_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.tracks({"v"}).ts().lag(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [NULL, 1, 2, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

Relative change between neighbouring states.

<!-- example: scribble/reference/registry/ts_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.tracks({"v"}).ts().returns() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 4      | [NULL, 1, 1, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

A moving average over a window.

<!-- example: scribble/reference/registry/ts_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0, 4.0, 8.0}))},
      {"w", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.tracks({"v"}).ts().rolling(2).mean() << "\n";
  return 0;
}
```

Output

```text
0  2.875
ptype: Series
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/ts_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.ts().diff() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ts: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ts: Registry::ts: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): select tracks
- [`cast`](cast.md): convert kinds

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="truediv.html">
    <span class="label">Previous</span>
    <span class="title">truediv</span>
  </a>
  <a class="next-link" href="unify.html">
    <span class="label">Next</span>
    <span class="title">unify</span>
  </a>
</div>
