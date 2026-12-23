<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7323f9de1e9e -->

# Registry::dtypes

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::dtypes() const
```

## What It Does

Gives the kind and element type of each track, as text, labelled by the track.

## Parameters

None.

## Returns

A `Slot` of text, one state per track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The element type of every track.

<!-- example: scribble/reference/registry/dtypes_1.cpp -->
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
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<float64>
1  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 2

Different kinds of track.

<!-- example: scribble/reference/registry/dtypes_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b"}))},
      {"n", Slot(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Note<utf8>
1  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/dtypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.dtypes() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtypes: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptypes`](ptypes.md): the kind only
- [`astype`](astype.md): change the types

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>
