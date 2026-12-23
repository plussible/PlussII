<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: be5effeec63f -->

# Registry::se

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::se(pluss::kindle::Axis axis = pluss::kindle::Axis::State, pluss::table::ErrorTarget target = pluss::table::ErrorTarget::Mean, const pluss::table::StatisticOptions& options = {}) const
pluss::scribble::Slot pluss::scribble::Registry::se(pluss::kindle::Axis axis, pluss::table::ErrorTarget target, const pluss::table::StatisticOptions& options, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives the standard error of each track, or of each state across the tracks: how far the mean or the median is likely to sit from the true value.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) works on each track; `Axis::Field` across tracks. |
| `target` | `Mean` (default) gives the error of the mean. `Median` is accepted by the call but refused with an error: only the mean is available. |
| `options` | `ddof` (default 1) is subtracted from the count in the divisor; `min_count` (default 1) is how many values a result needs, else it is missing. |

## Returns

A `Slot`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Both axes
- The default target and the refused one
- ddof and min_count
- A track that is not numbers
- An undefined registry

### Example 1

The standard error of the mean of each track.

<!-- example: scribble/reference/registry/se_1.cpp -->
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
  std::cout << data.se() << "\n";
  return 0;
}
```

Output

```text
0  0.6454972244
1  6.454972244
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks.

<!-- example: scribble/reference/registry/se_2.cpp -->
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
  std::cout << data.se(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  3.5
1  9.5
2  13
3  19
ptype: Series
```
<!-- /example -->

### Example 3

An error: only the standard error of the mean is available; the median target is refused, as it is for `DataFrame`.

<!-- example: scribble/reference/registry/se_3.cpp -->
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
    std::cout << data.se(pluss::scribble::Axis::State, pluss::table::ErrorTarget::Median) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: Registry::se: track 'score': Slot::se: only ErrorTarget::Mean is implemented in this pass
```
<!-- /example -->

### Example 4

`ddof` 0 divides by n instead of n-1.

<!-- example: scribble/reference/registry/se_4.cpp -->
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
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << data.se(pluss::scribble::Axis::State, pluss::table::ErrorTarget::Mean, options) << "\n";
  return 0;
}
```

Output

```text
0  0.5590169944
1  5.590169944
ptype: Series
```
<!-- /example -->

### Example 5

`min_count` is how many values a result needs; with more than the track holds, the result is missing.

<!-- example: scribble/reference/registry/se_5.cpp -->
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
  pluss::table::StatisticOptions options;
  options.min_count = 5;
  std::cout << data.se(pluss::scribble::Axis::State, pluss::table::ErrorTarget::Mean, options) << "\n";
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

### Example 6

A track that is not numbers is left out.

<!-- example: scribble/reference/registry/se_6.cpp -->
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
  std::cout << data.se() << "\n";
  return 0;
}
```

Output

```text
0  0.6454972244
ptype: Series
```
<!-- /example -->

### Example 7

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/se_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.se() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: Registry::se: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): standard deviation
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="search.html">
    <span class="label">Next</span>
    <span class="title">search</span>
  </a>
</div>
