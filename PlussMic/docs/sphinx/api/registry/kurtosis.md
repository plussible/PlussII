<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e640e832611c -->

# Registry::kurtosis

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::kurtosis(pluss::kindle::Axis axis = pluss::kindle::Axis::State, std::int64_t min_count = 4) const
pluss::scribble::Slot pluss::scribble::Registry::kurtosis(pluss::kindle::Axis axis, std::int64_t min_count, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the excess kurtosis: how heavy the tails are, for each track or across the tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) works on each track; `Axis::Field` across tracks. |
| `min_count` | How many values a result needs; fewer gives a missing value. Default 4. |

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

The kurtosis of each track.

<!-- example: scribble/reference/registry/kurtosis_1.cpp -->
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
  std::cout << data.kurtosis() << "\n";
  return 0;
}
```

Output

```text
0  4.272146532
1  -1.2
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks needs enough tracks at each state.

<!-- example: scribble/reference/registry/kurtosis_2.cpp -->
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
  std::cout << data.kurtosis(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  3.76434949
1  -0.612244898
2  0.1298701299
3  -2.812219872
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many values a result needs; the default is 4.

<!-- example: scribble/reference/registry/kurtosis_3.cpp -->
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
  std::cout << data.kurtosis(pluss::scribble::Axis::State, 5) << "\n";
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

<!-- example: scribble/reference/registry/kurtosis_4.cpp -->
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
  std::cout << data.kurtosis() << "\n";
  return 0;
}
```

Output

```text
0  4.272146532
ptype: Series
```
<!-- /example -->

### Example 5

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/kurtosis_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.kurtosis() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: Registry::kurtosis: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): spread
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kinds.html">
    <span class="label">Previous</span>
    <span class="title">kinds</span>
  </a>
  <a class="next-link" href="labels.html">
    <span class="label">Next</span>
    <span class="title">labels</span>
  </a>
</div>
