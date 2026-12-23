<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8bb7562e2462 -->

# Registry::csmin

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::csmin(pluss::kindle::Axis axis = pluss::kindle::Axis::State, bool skipnull = true) const
pluss::scribble::Slot pluss::scribble::Registry::csmin(pluss::kindle::Axis axis, bool skipnull, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Finds where the smallest value is: its position in each track, or with `Axis::Field` the name of the track that holds the smallest value at each state. Use `min` for the value itself.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) gives the position of the value in each track; `Axis::Field` gives, for each state, the name of the track that holds it. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing for a track that has one. |

## Returns

A `Slot`: positions with the default axis (numbers), track names with `Axis::Field` (text).

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The position of the smallest value in each track.

<!-- example: scribble/reference/registry/csmin_1.cpp -->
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
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks: the name of the track that holds the smallest value at each state.

<!-- example: scribble/reference/registry/csmin_2.cpp -->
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
  std::cout << data.csmin(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  score
1  score
2  score
3  score
ptype: Note
```
<!-- /example -->

### Example 3

With equal values, the first position is given.

<!-- example: scribble/reference/registry/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({4.0, 1.0, 4.0, 1.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
ptype: Series
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: scribble/reference/registry/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
0  3
1  0
ptype: Series
```
<!-- /example -->

### Example 5

With `skipnull` false, a missing value makes the result missing.

<!-- example: scribble/reference/registry/csmin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin(pluss::scribble::Axis::State, false) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  0
ptype: Series
```
<!-- /example -->

### Example 6

Across tracks of different lengths, each state uses the tracks that have it.

<!-- example: scribble/reference/registry/csmin_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.csmin(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  score
1  score
2  score
3  score
ptype: Note
```
<!-- /example -->

### Example 7

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/csmin_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
ptype: Series
```
<!-- /example -->

### Example 8

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/csmin_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.csmin() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: Registry::csmin: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`csmax`](csmax.md): the other end
- [`min`](min.md): the value itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>
