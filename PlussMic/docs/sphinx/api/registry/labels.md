<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5389db47043 -->

# Registry::labels

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistryLabelAccessor pluss::scribble::Registry::labels() const
```

## What It Does

Starts work on the labels of the states: reading them, setting them from a list or from tracks, turning them back into a track, sorting and handling named levels.

## Parameters

None.

## Returns

A `RegistryLabelAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The labels of the states, and whether there are any.

<!-- example: scribble/reference/registry/labels_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().values() << "\n" << data.labels().has() << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note

1
```
<!-- /example -->

### Example 2

Set labels from a list of text.

<!-- example: scribble/reference/registry/labels_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"x", "y", "z"}));
  std::cout << data.labels().values() << "\n";
  return 0;
}
```

Output

```text
0  x
1  y
2  z
ptype: Note
```
<!-- /example -->

### Example 3

Turn a track into the labels.

<!-- example: scribble/reference/registry/labels_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"name", Slot(pluss::make_note({"a", "b"}))}, {"v", Slot(pluss::make_series({1.0, 2.0}))}});
  const auto data = flat.labels().set("name");
  std::cout << data << "\n" << data.labels().values() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 2      | [1, 2]
========================================================================================================================

0  a
1  b
ptype: Note
```
<!-- /example -->

### Example 4

Turn the labels back into a track.

<!-- example: scribble/reference/registry/labels_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().reset("name") << "\n";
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
v     | Series | 3      | [1, 2, 3]
name  | Note   | 3      | [a, b, c]
========================================================================================================================
```
<!-- /example -->

### Example 5

Sort by label, descending.

<!-- example: scribble/reference/registry/labels_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().sort(false).labels().values() << "\n";
  return 0;
}
```

Output

```text
0  c
1  b
2  a
ptype: Note
```
<!-- /example -->

### Example 6

Check the order of the labels.

<!-- example: scribble/reference/registry/labels_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().monotonic() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/labels_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.labels().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "labels: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
labels: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`search`](search.md): choose states by label
- [`unstack`](unstack.md): spread a level into tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kurtosis.html">
    <span class="label">Previous</span>
    <span class="title">kurtosis</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>
