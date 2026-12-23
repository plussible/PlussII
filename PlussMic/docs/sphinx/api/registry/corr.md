<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 25454b848b9b -->

# Registry::corr

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::corr(pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson) const
pluss::scribble::Registry pluss::scribble::Registry::corr(pluss::table::ShelfCorrMethod method, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the correlation of every pair of numeric tracks as a square table, using the states both tracks have.

## Parameters

| Parameter | Meaning |
|---|---|
| `method` | `Pearson` (default) for linear association; `Spearman` for rank association; `KendallTau` for the agreement of orderings. |

## Returns

A new `Registry` with one track for each numeric track and one state for each, in the same order.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The correlation of every pair of tracks.

<!-- example: scribble/reference/registry/corr_1.cpp -->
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
  std::cout << data.corr() << "\n";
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
a     | Series | 3      | [1, 0.7745966692, -1]
b     | Series | 3      | [0.7745966692, 1, -0.7745966692]
c     | Series | 3      | [-1, -0.7745966692, 1]
========================================================================================================================
```
<!-- /example -->

### Example 2

Rank correlation instead of Pearson.

<!-- example: scribble/reference/registry/corr_2.cpp -->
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
  std::cout << data.corr(pluss::table::ShelfCorrMethod::Spearman) << "\n";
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
a     | Series | 3      | [1, 0.7378647874, -1]
b     | Series | 3      | [0.7378647874, 1, -0.7378647874]
c     | Series | 3      | [-1, -0.7378647874, 1]
========================================================================================================================
```
<!-- /example -->

### Example 3

Kendall's tau.

<!-- example: scribble/reference/registry/corr_3.cpp -->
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
  std::cout << data.corr(pluss::table::ShelfCorrMethod::KendallTau) << "\n";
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
a     | Series | 3      | [1, 0.6708203932, -1]
b     | Series | 3      | [0.6708203932, 1, -0.6708203932]
c     | Series | 3      | [-1, -0.6708203932, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/corr_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
      {"y", Slot(pluss::make_series({2.0, 4.0, 5.0, 4.0, 5.0}))},
  });
  std::cout << data.corr() << "\n";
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
x     | Series | 2      | [1, 0.7745966692]
y     | Series | 2      | [0.7745966692, 1]
========================================================================================================================
```
<!-- /example -->

### Example 5

Ragged tracks use the states both have.

<!-- example: scribble/reference/registry/corr_5.cpp -->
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
  std::cout << data.corr() << "\n";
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
x     | Series | 2      | [1, 0.9819805061]
y     | Series | 2      | [0.9819805061, 1]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/corr_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.corr() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`covar`](covar.md): covariance
- [`corr_with`](corr_with.md): against another registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="copy.html">
    <span class="label">Previous</span>
    <span class="title">copy</span>
  </a>
  <a class="next-link" href="corr_with.html">
    <span class="label">Next</span>
    <span class="title">corr_with</span>
  </a>
</div>
