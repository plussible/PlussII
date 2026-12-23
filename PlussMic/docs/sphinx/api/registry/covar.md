<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41ef751a3592 -->

# Registry::covar

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::covar(const pluss::table::StatisticOptions& options = {}) const
pluss::scribble::Registry pluss::scribble::Registry::covar(const pluss::table::StatisticOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the covariance of every pair of numeric tracks as a square table.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `ddof` (default 1) is subtracted from the count in the divisor; `min_count` (default 1) is how many states a pair needs, else its result is missing. |

## Returns

A new `Registry`, one track and one state for each numeric track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The covariance of every pair of numeric tracks.

<!-- example: scribble/reference/registry/covar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  std::cout << data.covar() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 3      | [2.5, 1.5, -2.5]
b     | Series | 3      | [1.5, 1.5, -1.5]
c     | Series | 3      | [-2.5, -1.5, 2.5]
========================================================================================================================
```
<!-- /example -->

### Example 2

`ddof` 0 divides by n.

<!-- example: scribble/reference/registry/covar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << data.covar(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Series | 3      | [2, 1.2, -2]
b     | Series | 3      | [1.2, 1.2, -1.2]
c     | Series | 3      | [-2, -1.2, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

`min_count` is how many states a pair needs.

<!-- example: scribble/reference/registry/covar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"b", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
      {"c", Slot(pluss::make_series({5.0, 4.0, 3.0, 2.0, 1.0}))},
  });
  pluss::table::StatisticOptions options;
  options.min_count = 6;
  std::cout << data.covar(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Null  | 3      | [NULL, NULL, NULL]
b     | Null  | 3      | [NULL, NULL, NULL]
c     | Null  | 3      | [NULL, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

Ragged tracks use the states both have.

<!-- example: scribble/reference/registry/covar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Slot(pluss::make_series({2.0, 4.0, 5.0}))},
  });
  std::cout << data.covar() << "\n";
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
x     | Series | 2      | [2.5, 1.5]
y     | Series | 2      | [1.5, 2.333333333]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/covar_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.covar() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr`](corr.md): correlation
- [`describe`](describe.md): a summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count_kinds.html">
    <span class="label">Previous</span>
    <span class="title">count_kinds</span>
  </a>
  <a class="next-link" href="csmax.html">
    <span class="label">Next</span>
    <span class="title">csmax</span>
  </a>
</div>
