<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 15f3924c4a03 -->

# Registry::ndistinct

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::ndistinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Counts the distinct values in each track.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `dropnull` (default true) leaves missing values out of the count; false counts them as one more value. |

## Returns

A new `Registry` with the count for each track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

How many different values each track holds.

<!-- example: scribble/reference/registry/ndistinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.ndistinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=1
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Series | 1      | [3]
score | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 2

A missing value is not counted by default.

<!-- example: scribble/reference/registry/ndistinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.ndistinct() << "\n";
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
x     | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false, missing counts as one more.

<!-- example: scribble/reference/registry/ndistinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.ndistinct(options) << "\n";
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
x     | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/ndistinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.ndistinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ndistinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ndistinct: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tally`](tally.md): count each value
- [`count`](count.md): count all values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mul.html">
    <span class="label">Previous</span>
    <span class="title">mul</span>
  </a>
  <a class="next-link" href="ne.html">
    <span class="label">Next</span>
    <span class="title">ne</span>
  </a>
</div>
