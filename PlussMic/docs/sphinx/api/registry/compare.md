<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 69ca1e460f62 -->

# Registry::compare

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::compare(const pluss::scribble::Registry& other) const
pluss::scribble::Registry pluss::scribble::Registry::compare(const pluss::scribble::Registry& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

Compares two registries value by value and gives true where they differ.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The registry to compare with. |
| `policy` | How tracks of different lengths line up; without it they are compared over the shorter length. |

## Returns

A new `Registry` of true and false.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

True where the two registries hold different values.

<!-- example: scribble/reference/registry/compare_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 7.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.compare(more) << "\n";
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
id    | Series | 4      | [false, false, true, false]
city  | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 2

Identical registries give all false.

<!-- example: scribble/reference/registry/compare_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  std::cout << people.compare(more) << "\n";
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
id    | Series | 4      | [false, false, false, false]
city  | Series | 4      | [false, false, false, false]
========================================================================================================================
```
<!-- /example -->

### Example 3

With a policy that allows padding, the states a shorter track lacks are missing in the result.

<!-- example: scribble/reference/registry/compare_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto more = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
  });
  pluss::kindle::RaggedPolicy policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  policy.absent = pluss::kindle::RaggedAbsent::Null;
  std::cout << people.compare(more, policy) << "\n";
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
a     | Series | 4      | [false, false, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

Without a policy, tracks of different lengths are compared over the shorter length.

<!-- example: scribble/reference/registry/compare_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  const auto more = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << people.compare(more) << "\n";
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
a     | Series | 2      | [false, false]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/compare_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto people = Registry({
      {"id", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Registry({
      {"id", Slot(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Slot(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Registry none;
  try {
    std::cout << none.compare(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
compare: Registry::ne: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`equals`](equals.md): one yes or no
- [`match`](match.md): bring both onto the same tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="combine.html">
    <span class="label">Previous</span>
    <span class="title">combine</span>
  </a>
  <a class="next-link" href="conform.html">
    <span class="label">Next</span>
    <span class="title">conform</span>
  </a>
</div>
