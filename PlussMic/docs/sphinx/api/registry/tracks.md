<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 20939427e3dc -->

# Registry::tracks

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
const std::vector<std::string>& pluss::scribble::Registry::tracks() const
pluss::scribble::Slot pluss::scribble::Registry::tracks(std::string_view key) const
pluss::scribble::Registry pluss::scribble::Registry::tracks(std::span<const std::string_view> keys) const
pluss::scribble::Registry pluss::scribble::Registry::tracks(std::initializer_list<std::string_view> keys) const
template <typename NameRange> pluss::scribble::Registry pluss::scribble::Registry::tracks(const NameRange& keys) const
```

## What It Does

Reads the tracks: the list of names, one slot by name, or a registry of some of them.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The name of the slot to read. |
| `keys` | The tracks to keep, in the order wanted; the result has them in that order. |

## Returns

A vector of names, a `Slot`, or a new `Registry`, by overload.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The names of the tracks, in order.

<!-- example: scribble/reference/registry/tracks_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto& names = data.tracks();
  for (const auto& name : names) std::cout << name << "\n";
  return 0;
}
```

Output

```text
score
visits
```
<!-- /example -->

### Example 2

One track by name gives its slot.

<!-- example: scribble/reference/registry/tracks_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.tracks("score") << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  2
Name: score, ptype: Series
```
<!-- /example -->

### Example 3

Several tracks give a smaller registry, in the order asked.

<!-- example: scribble/reference/registry/tracks_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.tracks({"visits", "score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 4      | [10, 20, 30, 40]
score  | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

A vector of names works the same way.

<!-- example: scribble/reference/registry/tracks_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const std::vector<std::string_view> wanted = {"visits"};
  std::cout << data.tracks(wanted) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 4      | [10, 20, 30, 40]
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a track that is not there is refused.

<!-- example: scribble/reference/registry/tracks_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << data.tracks("height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tracks: Registry: track 'height' not found
```
<!-- /example -->

### Example 6

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/tracks_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.tracks("score") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tracks: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tracks: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`get`](get.md): a slot that may be absent
- [`contains`](contains.md): whether a track exists
- [`drop`](drop.md): remove tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="transform.html">
    <span class="label">Next</span>
    <span class="title">transform</span>
  </a>
</div>
