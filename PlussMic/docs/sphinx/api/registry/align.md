<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e07249f948c8 -->

# Registry::align

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::align(const pluss::scribble::Slot& new_labels) const
pluss::scribble::Registry pluss::scribble::Registry::align(const pluss::scribble::Slot& new_labels, const pluss::mic::FillValue& fill) const
```

## What It Does

Puts the states in the order of a list of labels, adding missing states for labels the registry does not have.

## Parameters

| Parameter | Meaning |
|---|---|
| `new_labels` | The labels the result takes, in order. |
| `fill` | A number for the states that were missing; without it they are missing. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Put the states in the order of new labels; a label the registry lacks gives a missing value.

<!-- example: scribble/reference/registry/align_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data0 = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = data0.labels().set(pluss::make_note({"a", "b"}));
  std::cout << data.align(Slot(pluss::make_note({"b", "a", "c"}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 3      | [2, 1, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 2

With a fill the missing states get that number.

<!-- example: scribble/reference/registry/align_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data0 = Registry({
      {"v", Slot(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = data0.labels().set(pluss::make_note({"a", "b"}));
  std::cout << data.align(Slot(pluss::make_note({"b", "a", "c"})), 0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 3      | [2, 1, 0]
========================================================================================================================
```
<!-- /example -->

### Example 3

A registry with no labels of its own is labelled by position, so text labels match nothing.

<!-- example: scribble/reference/registry/align_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"v", Slot(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Slot(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.align(Slot(pluss::make_note({"a"}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Null  | 1      | [NULL]
w     | Null  | 1      | [NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/align_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  Registry none;
  try {
    std::cout << none.align(Slot(pluss::make_note({"a"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`labels`](labels.md): set the labels
- [`conform`](conform.md): align the tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate.html">
    <span class="label">Previous</span>
    <span class="title">aggregate</span>
  </a>
  <a class="next-link" href="all.html">
    <span class="label">Next</span>
    <span class="title">all</span>
  </a>
</div>
