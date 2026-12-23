<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c9273f729762 -->

# Registry::search

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
RegistrySearchAccessor pluss::scribble::Registry::search() const
```

## What It Does

Starts the choice of states by position or by label: `at`, `slice`, `take`, `labels` and `span`.

## Parameters

None.

## Returns

A `RegistrySearchAccessor`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

One state by position.

<!-- example: scribble/reference/registry/search_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().at(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 2

A range of states.

<!-- example: scribble/reference/registry/search_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().slice(0, 2) << "\n";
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
```
<!-- /example -->

### Example 3

States by position, in the order given.

<!-- example: scribble/reference/registry/search_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().take({2, 0}) << "\n";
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
v     | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

States by label.

<!-- example: scribble/reference/registry/search_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().labels("b") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
v     | Series | 1      | [2]
========================================================================================================================
```
<!-- /example -->

### Example 5

Several labels.

<!-- example: scribble/reference/registry/search_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().labels({"a", "c"}) << "\n";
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
v     | Series | 2      | [1, 3]
========================================================================================================================
```
<!-- /example -->

### Example 6

States between two labels.

<!-- example: scribble/reference/registry/search_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.search().span("a", "b") << "\n";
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
```
<!-- /example -->

### Example 7

An error: a label that does not exist.

<!-- example: scribble/reference/registry/search_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto flat = Registry({{"v", Slot(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  try {
    std::cout << data.search().labels("zz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
search: Registry::search().labels: label not found 'zz'
```
<!-- /example -->

### Example 8

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/search_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry none;
  try {
    std::cout << none.search().at(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "search: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
search: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): a range by position
- [`take`](take.md): states by position
- [`labels`](labels.md): the labels of the registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="se.html">
    <span class="label">Previous</span>
    <span class="title">se</span>
  </a>
  <a class="next-link" href="select.html">
    <span class="label">Next</span>
    <span class="title">select</span>
  </a>
</div>
