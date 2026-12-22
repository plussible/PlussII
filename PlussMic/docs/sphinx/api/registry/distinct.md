<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eaa9360d9b2d -->

# Registry::distinct

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::distinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Keeps the distinct values of each track, in the order first seen. Each track is treated on its own, so the tracks can end up with different lengths; to remove repeated states use `drop_duplicates`.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `dropnull` (default true) leaves missing values out; false keeps one missing value as a value of its own. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Each track keeps its distinct values, in first-seen order.

<!-- example: scribble/reference/registry/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"n", Slot(pluss::make_series({1.0, 2.0, 1.0, 3.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 3      | [Accra, Tema, Ho]
n     | Series | 3      | [1, 2, 3]
========================================================================================================================
```
<!-- /example -->

### Example 2

Missing values are left out by default.

<!-- example: scribble/reference/registry/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=2
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 2      | [1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `dropnull` false, a missing value counts as a value.

<!-- example: scribble/reference/registry/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=1
states=3
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
x     | Series | 3      | [1, NULL, 4]
========================================================================================================================
```
<!-- /example -->

### Example 4

Tracks end up with their own lengths: `score` repeats 1, `visits` does not.

<!-- example: scribble/reference/registry/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.distinct() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=3 to 4
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [3, 1, 4]
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/distinct_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.distinct() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop_duplicates`](drop_duplicates.md): remove repeated states
- [`duplicated`](duplicated.md): mark the repeats
- [`ndistinct`](ndistinct.md): count the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>
