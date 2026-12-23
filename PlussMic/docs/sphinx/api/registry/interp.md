<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e0b4492286b5 -->

# Registry::interp

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::interp(pluss::msharp::RangeView::Of<std::string_view> fields = {}, std::int64_t limit = -1) const
pluss::scribble::Registry pluss::scribble::Registry::interp(pluss::msharp::RangeView::Of<std::string_view> fields, std::int64_t limit, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Fills missing numbers by drawing a straight line between the present values on each side of a gap.

## Parameters

| Parameter | Meaning |
|---|---|
| `fields` | The tracks to fill; without them every track. |
| `limit` | The most missing values to fill in one gap; -1 (default) fills them all. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Fill missing values on a straight line between the present neighbours.

<!-- example: scribble/reference/registry/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.interp() << "\n";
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
x     | Series | 4      | [1, 2, 3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

`limit` fills at most that many in a state.

<!-- example: scribble/reference/registry/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.interp({}, 1) << "\n";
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
x     | Series | 4      | [1, 2, NULL, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

Only some tracks.

<!-- example: scribble/reference/registry/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"y", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  const std::vector<std::string_view> chosen = {"x"};
  std::cout << data.interp(chosen) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 4      | [1, 2, 3, 4]
y     | Series | 4      | [1, NULL, NULL, 4]
========================================================================================================================
```
<!-- /example -->

### Example 4

A gap at the start or end has no neighbour on one side and stays missing.

<!-- example: scribble/reference/registry/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({9.0, 2.0, 9.0, 4.0, 9.0}), pluss::make_series({false, true, false, true, false}))},
  });
  std::cout << data.interp() << "\n";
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
x     | Series | 5      | [NULL, 2, 3, ..., NULL]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a named track must exist.

<!-- example: scribble/reference/registry/interp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  try {
    const std::vector<std::string_view> chosen = {"height"};
    std::cout << data.interp(chosen) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Registry::interp: unknown track 'height'
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/interp_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.interp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Registry::interp: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): carry the last value forward
- [`fillnull`](fillnull.md): fill with one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="insert.html">
    <span class="label">Previous</span>
    <span class="title">insert</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>
