<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 84a417404762 -->

# Registry::count

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::count(pluss::kindle::Axis axis = pluss::kindle::Axis::State) const
pluss::scribble::Slot pluss::scribble::Registry::count(pluss::kindle::Axis axis, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Counts the values that are present: in each track, or in each state across the tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) counts each track; `Axis::Field` counts, at each state, the tracks that have a value there. |

## Returns

A `Slot` of counts.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The number of values in each track.

<!-- example: scribble/reference/registry/count_1.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
0  4
1  4
ptype: Series
```
<!-- /example -->

### Example 2

Across tracks: how many tracks have a value at each state.

<!-- example: scribble/reference/registry/count_2.cpp -->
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
  std::cout << data.count(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  2
1  2
2  1
3  1
ptype: Series
```
<!-- /example -->

### Example 3

Missing values are not counted.

<!-- example: scribble/reference/registry/count_3.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
ptype: Series
```
<!-- /example -->

### Example 4

A track that is not numbers is counted too.

<!-- example: scribble/reference/registry/count_4.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
0  4
1  4
ptype: Series
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/count_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: Registry::count: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): add them up
- [`mean`](mean.md): their average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_with.html">
    <span class="label">Previous</span>
    <span class="title">corr_with</span>
  </a>
  <a class="next-link" href="count_kinds.html">
    <span class="label">Next</span>
    <span class="title">count_kinds</span>
  </a>
</div>
