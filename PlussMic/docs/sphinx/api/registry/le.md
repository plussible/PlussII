<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8d62fbcebe26 -->

# Registry::le

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::le(const pluss::scribble::Registry& other) const
pluss::scribble::Registry pluss::scribble::Registry::le(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy) const
pluss::scribble::Registry pluss::scribble::Registry::le(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::le(double other) const
pluss::scribble::Registry pluss::scribble::Registry::le(double other, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::le(std::string_view other) const
pluss::scribble::Registry pluss::scribble::Registry::le(std::string_view other, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Compares every value with a number, a piece of text or the matching state of another registry, and gives true or false for each. The result has the same tracks and lengths as the registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, a piece of text, or a registry. |
| `policy` | How a ragged registry is lined up with the other, as for the arithmetic methods. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` with unequal lengths, for example), and when either registry was declared without a value. A text track compared with a number, or a number track with text, gives false.

## Practical Examples

### Example 1

Which values are at most a number.

<!-- example: scribble/reference/registry/le_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.le(3.0) << "\n";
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
score  | Series | 4      | [true, true, false, true]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

Compare with another registry, state by state.

<!-- example: scribble/reference/registry/le_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.le(other) << "\n";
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
score  | Series | 4      | [false, true, false, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

Text tracks compare with text.

<!-- example: scribble/reference/registry/le_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.le("Ho") << "\n";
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
city  | Series | 3      | [true, false, true]
rank  | Series | 3      | [true, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

A shorter registry: a policy says what the missing states become.

<!-- example: scribble/reference/registry/le_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.le(other, policy) << "\n";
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
score  | Series | 4      | [false, true, false, NULL]
visits | Series | 4      | [false, false, false, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 5

A missing value gives a missing answer, never true or false.

<!-- example: scribble/reference/registry/le_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.le(3.0) << "\n";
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
score | Series | 3      | [true, NULL, false]
========================================================================================================================
```
<!-- /example -->

### Example 6

A text track compared with a number gives false everywhere, never an error.

<!-- example: scribble/reference/registry/le_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.le(2.0) << "\n";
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
city  | Series | 3      | [false, false, false]
rank  | Series | 3      | [true, true, false]
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: with `Exact`, registries of different lengths are refused.

<!-- example: scribble/reference/registry/le_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto other = Registry({
      {"score", Slot(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.le(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "le: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
le: Registry::le: the slots have different lengths (4 and 3)
```
<!-- /example -->

### Example 8

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/le_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.le(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "le: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
le: Registry::le: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`eq`](eq.md): the other comparisons
- [`ne`](ne.md): the other comparisons
- [`lt`](lt.md): the other comparisons

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="land.html">
    <span class="label">Previous</span>
    <span class="title">land</span>
  </a>
  <a class="next-link" href="lengthen.html">
    <span class="label">Next</span>
    <span class="title">lengthen</span>
  </a>
</div>
