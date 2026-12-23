<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 250186dd78c8 -->

# Registry::fillinvalid

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::fillinvalid(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces missing, NaN and infinite values with one value, in every track that can hold it.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The replacement: a number, text or other `pluss::mic::FillValue`. Tracks of a type that cannot hold it are left as they are. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Replaces missing, NaN and infinite values with a number.

<!-- example: scribble/reference/registry/fillinvalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.fillinvalid(0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 0, 0, 0]
visits | Series | 4      | [10, 20, 0, 40]
========================================================================================================================
```
<!-- /example -->

### Example 2

A fill value built from a number.

<!-- example: scribble/reference/registry/fillinvalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  std::cout << data.fillinvalid(pluss::mic::FillValue(-1)) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, -1, -1, -1]
visits | Series | 4      | [10, 20, -1, 40]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: these fills need a number, and text is refused.

<!-- example: scribble/reference/registry/fillinvalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}), pluss::make_series({true, true, false, true}))},
  });
  pluss::mic::FillValue text("none");
  try {
    std::cout << data.fillinvalid(text) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillinvalid: Registry::fillinvalid: this fill needs a number, not text
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fillinvalid_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fillinvalid(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillinvalid: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill missing values
- [`dropinvalid`](dropinvalid.md): drop the states instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillinf.html">
    <span class="label">Previous</span>
    <span class="title">fillinf</span>
  </a>
  <a class="next-link" href="fillnan.html">
    <span class="label">Next</span>
    <span class="title">fillnan</span>
  </a>
</div>
