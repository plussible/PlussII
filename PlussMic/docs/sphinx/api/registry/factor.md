<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fb1425e109f3 -->

# Registry::factor

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::factor(std::string_view field, bool ordered = false, bool sort_levels = false) const
```

## What It Does

Splits a track into value numbers (`codes`) and the list of distinct values (`levels`).

## Parameters

| Parameter | Meaning |
|---|---|
| `field` | The track to split. |
| `ordered` | True marks the values as ordered; default false. |
| `sort_levels` | True lists the values sorted; false (default) in first-seen order. |

## Returns

A new `Registry` with the tracks `codes` and `levels`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The track as value numbers and the list of values.

<!-- example: scribble/reference/registry/factor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.factor("q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
codes  | Series | 4      | [0, 1, 0, 1]
levels | Note   | 2      | [q1, q2]
========================================================================================================================
```
<!-- /example -->

### Example 2

`sort_levels` lists the values in sorted order.

<!-- example: scribble/reference/registry/factor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"q", Slot(pluss::make_note({"b", "a", "b"}))},
  });
  std::cout << sales.factor("q", false, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2 to 3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
codes  | Series | 3      | [1, 0, 1]
levels | Note   | 2      | [a, b]
========================================================================================================================
```
<!-- /example -->

### Example 3

`ordered` marks the values as having an order; the output shows the same codes and levels.

<!-- example: scribble/reference/registry/factor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.factor("q", true, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
codes  | Series | 4      | [0, 1, 0, 1]
levels | Note   | 2      | [q1, q2]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the track must exist.

<!-- example: scribble/reference/registry/factor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto sales = Registry({
      {"region", Slot(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Slot(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.factor("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
factor: Registry::factor: unknown track 'zzz'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/factor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.factor("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
factor: Registry::factor: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`encode`](encode.md): encode in place
- [`distinct`](distinct.md): the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="extend.html">
    <span class="label">Previous</span>
    <span class="title">extend</span>
  </a>
  <a class="next-link" href="featurize.html">
    <span class="label">Next</span>
    <span class="title">featurize</span>
  </a>
</div>
