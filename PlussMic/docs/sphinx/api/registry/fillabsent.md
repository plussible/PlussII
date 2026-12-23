<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 370aa7755808 -->

# Registry::fillabsent

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::fillabsent(const pluss::mic::FillValue& value) const
pluss::scribble::Registry pluss::scribble::Registry::fillabsent(const pluss::mic::FillValue& value, const pluss::kindle::TabelizePolicy& policy) const
```

## What It Does

Fills the states a shorter track does not have, so every track reaches the same length. An absent state is not a missing value: it is past the end of the track.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into an absent state: a number, text or other `pluss::mic::FillValue`. |
| `policy` | How the tracks line up first: `align` (`Outer`, the default, uses the longest; other values are refused, since filling needs every state kept), `align_by`, `fill`, `fill_scalar`, `fills` and the other tracks of the tabelize policy. |

## Returns

A new `Registry` with equal-length tracks. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

A shorter track is padded to the longest with a value.

<!-- example: scribble/reference/registry/fillabsent_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.fillabsent(0.0) << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, 0, 0]
========================================================================================================================
```
<!-- /example -->

### Example 2

Aligned from the tail: the front is padded.

<!-- example: scribble/reference/registry/fillabsent_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Outer;
  std::cout << data.fillabsent(-1.0, policy) << "\n";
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
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 4      | [10, 20, -1, -1]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: `Inner` drops states instead of keeping them, so filling is refused.

<!-- example: scribble/reference/registry/fillabsent_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  pluss::kindle::TabelizePolicy policy;
  policy.align = pluss::kindle::Align::Inner;
  try {
    std::cout << data.fillabsent(0.0, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Registry::fillabsent: outer alignment is required to retain all states
```
<!-- /example -->

### Example 4

Equal lengths: nothing to fill.

<!-- example: scribble/reference/registry/fillabsent_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
      {"b", Slot(pluss::make_series({3.0, 4.0}))},
  });
  std::cout << data.fillabsent(0.0) << "\n";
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
a     | Series | 2      | [1, 2]
b     | Series | 2      | [3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/fillabsent_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.fillabsent(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillabsent: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillabsent: Registry::fillabsent: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isabsent`](isabsent.md): mark the absent states
- [`fillnull`](fillnull.md): fill missing values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fieldaxis.html">
    <span class="label">Previous</span>
    <span class="title">fieldaxis</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>
