<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ae8137543909 -->

# Registry::count_kinds

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::count_kinds() const
```

## What It Does

Counts, for every track, the missing, NaN, positive infinite, negative infinite and finite values, and the total. The first four never overlap.

## Parameters

None.

## Returns

A new `Registry` with one state per kind for each track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Counts of each kind of value, for every track.

<!-- example: scribble/reference/registry/count_kinds_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, std::numeric_limits<double>::quiet_NaN(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), 5.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series({true, true, false, true, true}))},
  });
  std::cout << data.count_kinds() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 2      | [0, 1]
nan    | Series | 2      | [1, 0]
posinf | Series | 2      | [1, 0]
neginf | Series | 2      | [1, 0]
finite | Series | 2      | [2, 4]
total  | Series | 2      | [5, 5]
========================================================================================================================
```
<!-- /example -->

### Example 2

A clean registry has only finite values.

<!-- example: scribble/reference/registry/count_kinds_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.count_kinds() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=6
states=1
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
null   | Series | 1      | [0]
nan    | Series | 1      | [0]
posinf | Series | 1      | [0]
neginf | Series | 1      | [0]
finite | Series | 1      | [3]
total  | Series | 1      | [3]
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/count_kinds_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.count_kinds() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count_kinds: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count_kinds: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): mark missing values
- [`invalid`](invalid.md): mark all unusable values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count.html">
    <span class="label">Previous</span>
    <span class="title">count</span>
  </a>
  <a class="next-link" href="covar.html">
    <span class="label">Next</span>
    <span class="title">covar</span>
  </a>
</div>
