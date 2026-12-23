<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd4f75b894f3 -->

# Registry::query

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::query(const QueryFn& fn) const
```

## What It Does

Keeps the states for which a function of the registry gives true.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function that takes the registry and returns a `pluss::Series` of true and false, one for each state. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Keep the states where a test on the registry is true.

<!-- example: scribble/reference/registry/query_1.cpp -->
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
  std::cout << data.query([](const Registry& c) { return c.tracks("v").gt(4.0); }) << "\n";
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
v     | Series | 3      | [5, 9, 12]
w     | Series | 3      | [4, 6, 8]
========================================================================================================================
```
<!-- /example -->

### Example 2

The test may use several tracks.

<!-- example: scribble/reference/registry/query_2.cpp -->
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
  std::cout << data.query([](const Registry& c) {
      return (c.tracks("v").gt(4.0)).land(c.tracks("w").lt(8.0));
    }) << "\n";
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
v     | Series | 2      | [5, 9]
w     | Series | 2      | [4, 6]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the test must give true and false, not numbers.

<!-- example: scribble/reference/registry/query_3.cpp -->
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
  try {
    std::cout << data.query([](const Registry& c) { return c.tracks("v"); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
query: Registry::filter: bool mask dtype must be Bool
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/query_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.query([](const Registry&) { return pluss::make_series({true}); }) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "query: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
query: Registry::filter: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`filter`](filter.md): give the flags yourself
- [`where`](where.md): keep the registry's shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="put_.html">
    <span class="label">Previous</span>
    <span class="title">put_</span>
  </a>
  <a class="next-link" href="radd.html">
    <span class="label">Next</span>
    <span class="title">radd</span>
  </a>
</div>
