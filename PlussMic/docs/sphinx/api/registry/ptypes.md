<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 39e1b334d187 -->

# Registry::ptypes

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::ptypes() const
```

## What It Does

Gives the kind of each track (`Series`, `Note`, ...), as text, labelled by the track.

## Parameters

None.

## Returns

A `Slot` of text, one state per track.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The kind of each track.

<!-- example: scribble/reference/registry/ptypes_1.cpp -->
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
  std::cout << data.ptypes() << "\n";
  return 0;
}
```

Output

```text
0  Series
1  Series
ptype: Note
```
<!-- /example -->

### Example 2

Different kinds of track.

<!-- example: scribble/reference/registry/ptypes_2.cpp -->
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
  std::cout << data.ptypes() << "\n";
  return 0;
}
```

Output

```text
0  Note
1  Series
ptype: Note
```
<!-- /example -->

### Example 3

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/ptypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.ptypes() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ptypes: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): kind and element type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="profiles.html">
    <span class="label">Previous</span>
    <span class="title">profiles</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>
