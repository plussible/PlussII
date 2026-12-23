<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5704b300160d -->

# Registry::astype

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::astype(pluss::codem::ScalarType dtype) const
pluss::scribble::Registry pluss::scribble::Registry::astype(std::initializer_list<std::pair<std::string_view, pluss::codem::ScalarType>> field_dtypes) const
pluss::scribble::Registry pluss::scribble::Registry::astype(pluss::msharp::RangeView::Of<std::pair<std::string_view, pluss::codem::ScalarType>> field_dtypes) const
```

## What It Does

Converts the values of every track, or of chosen tracks, to another number type.

## Parameters

| Parameter | Meaning |
|---|---|
| `dtype` | The type for every track. |
| `field_dtypes` | Key and type pairs, for chosen tracks only. |

## Returns

A new `Registry`. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Every track to another type.

<!-- example: scribble/reference/registry/astype_1.cpp -->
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
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted.dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<int64>
1  Series<int64>
ptype: Note
```
<!-- /example -->

### Example 2

Chosen tracks to chosen types.

<!-- example: scribble/reference/registry/astype_2.cpp -->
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
  const auto converted = data.astype({{"score", pluss::codem::ScalarType::Int64}});
  std::cout << converted.dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<int64>
1  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 3

Values are converted, not just relabelled.

<!-- example: scribble/reference/registry/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.9, 2.1, -0.5}))},
  });
  const auto converted = data.astype(pluss::codem::ScalarType::Int64);
  std::cout << converted << "\n";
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
x     | Series | 3      | [1, 2, 0]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a named track must exist.

<!-- example: scribble/reference/registry/astype_4.cpp -->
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
  try {
    std::cout << data.astype({{"height", pluss::codem::ScalarType::Int64}}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Registry::astype: unknown track 'height'
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/astype_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.astype(pluss::codem::ScalarType::Int64) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: Registry::astype: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): read the types
- [`cast`](cast.md): more conversions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="assign.html">
    <span class="label">Previous</span>
    <span class="title">assign</span>
  </a>
  <a class="next-link" href="audit_keys.html">
    <span class="label">Next</span>
    <span class="title">audit_keys</span>
  </a>
</div>
