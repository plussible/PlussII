<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8bc4cf4f12da -->

# Registry::lt

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::lt(const pluss::scribble::Registry& other, bool strict = true) const
pluss::scribble::Registry pluss::scribble::Registry::lt(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, bool strict = true) const
pluss::scribble::Registry pluss::scribble::Registry::lt(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy, bool strict, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::lt(double other, bool strict = true) const
pluss::scribble::Registry pluss::scribble::Registry::lt(double other, bool strict, const pluss::scribble::Policy::Kinds& kinds) const
pluss::scribble::Registry pluss::scribble::Registry::lt(std::string_view other, bool strict = true) const
pluss::scribble::Registry pluss::scribble::Registry::lt(std::string_view other, bool strict, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Compares every value with a number, a piece of text or the matching state of another registry, and gives true or false for each. The result has the same tracks and lengths as the registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, a piece of text, or a registry. |
| `policy` | How a ragged registry is lined up with the other, as for the arithmetic methods. |
| `strict` | True (default) excludes equal values; false includes them. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` with unequal lengths, for example), and when either registry was declared without a value. A text track compared with a number, or a number track with text, gives false.

## Practical Examples

### Example 1

Which values are less than a number.

<!-- example: scribble/reference/registry/lt_1.cpp -->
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
  std::cout << data.lt(3.0) << "\n";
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
score  | Series | 4      | [false, true, false, true]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

Compare with another registry, state by state.

<!-- example: scribble/reference/registry/lt_2.cpp -->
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
  std::cout << data.lt(other) << "\n";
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
score  | Series | 4      | [false, false, false, false]
visits | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

Text tracks compare with text.

<!-- example: scribble/reference/registry/lt_3.cpp -->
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
  std::cout << data.lt("Ho") << "\n";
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
city  | Series | 3      | [true, false, false]
rank  | Series | 3      | [true, true, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

A shorter registry: a policy says what the missing states become.

<!-- example: scribble/reference/registry/lt_4.cpp -->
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
  std::cout << data.lt(other, policy) << "\n";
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
score  | Series | 4      | [false, false, false, NULL]
visits | Series | 4      | [false, false, false, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 5

A missing value gives a missing answer, never true or false.

<!-- example: scribble/reference/registry/lt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.lt(3.0) << "\n";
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
score | Series | 3      | [false, NULL, false]
========================================================================================================================
```
<!-- /example -->

### Example 6

`strict` false also accepts equal values.

<!-- example: scribble/reference/registry/lt_6.cpp -->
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
  std::cout << data.lt(3.0, false) << "\n";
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

### Example 7

A text track compared with a number gives false everywhere, never an error.

<!-- example: scribble/reference/registry/lt_7.cpp -->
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
  std::cout << data.lt(2.0) << "\n";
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
rank  | Series | 3      | [true, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: with `Exact`, registries of different lengths are refused.

<!-- example: scribble/reference/registry/lt_8.cpp -->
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
    std::cout << data.lt(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lt: Registry::lt: the slots have different lengths (4 and 3)
```
<!-- /example -->

### Example 9

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/lt_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.lt(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lt: Registry::lt: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`eq`](eq.md): the other comparisons
- [`ne`](ne.md): the other comparisons
- [`gt`](gt.md): the other comparisons

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lor.html">
    <span class="label">Previous</span>
    <span class="title">lor</span>
  </a>
  <a class="next-link" href="lxor.html">
    <span class="label">Next</span>
    <span class="title">lxor</span>
  </a>
</div>
