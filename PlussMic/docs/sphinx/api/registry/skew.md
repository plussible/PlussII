<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09bced20510d -->

# Registry::skew

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::skew(pluss::kindle::Axis axis = pluss::kindle::Axis::State, std::int64_t min_count = 3) const
pluss::scribble::Slot pluss::scribble::Registry::skew(pluss::kindle::Axis axis, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the skewness: how lopsided the values are, for each track or across the tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) works on each track; `Axis::Field` across tracks. |
| `min_count` | How many values a result needs; fewer gives a missing value. Default 3. |

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The skew of each track.

<!-- example: scribble/reference/registry/skew_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({1.0, 2.0, 3.0, 10.0, 2.0}))},
      {"visits", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
  });
  std::cout << data.skew() << "\n";
  return 0;
}
```

Output

```text
0  2.028699102
1  0
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks needs enough tracks at each state.

<!-- example: scribble/reference/registry/skew_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 10.0}))},
      {"b", Slot(pluss::make_series({2.0, 2.0, 5.0, 1.0}))},
      {"c", Slot(pluss::make_series({9.0, 1.0, 1.0, 4.0}))},
      {"d", Slot(pluss::make_series({3.0, 3.0, 8.0, 2.0}))},
      {"e", Slot(pluss::make_series({1.0, 1.0, 2.0, 9.0}))},
  });
  std::cout << data.skew(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  1.912899359
1  0.5122408326
2  0.9266785331
3  0.3472750954
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many values a result needs; the default is 3.

<!-- example: scribble/reference/registry/skew_3.cpp -->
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
  std::cout << data.skew(pluss::scribble::Axis::State, 5) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
ptype: Null
```
<!-- /example -->

### Example 4

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/skew_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Slot(pluss::make_series({1.0, 2.0, 3.0, 10.0, 2.0}))},
  });
  std::cout << data.skew() << "\n";
  return 0;
}
```

Output

```text
0  2.028699102
ptype: Series
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/skew_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.skew() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
skew: Registry::skew: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): spread
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="similarity.html">
    <span class="label">Previous</span>
    <span class="title">similarity</span>
  </a>
  <a class="next-link" href="slice.html">
    <span class="label">Next</span>
    <span class="title">slice</span>
  </a>
</div>
