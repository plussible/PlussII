<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e70d6ed7f17e -->

# Registry::std

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::std() const
pluss::scribble::Slot pluss::scribble::Registry::std(pluss::kindle::Axis axis) const
pluss::scribble::Slot pluss::scribble::Registry::std(const RegistryReduceOptions& options) const
```

## What It Does

Gives the standard deviation of the numbers of each track, or of each state across tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) reduces each track; `Axis::Field` reduces across the tracks at each state. |
| `options` | A `RegistryReduceOptions`; its tracks are listed on [`Registry::sum`](sum.md). |

## Returns

A `Slot`: one value for each track with the default axis, one value for each state with `Axis::Field`.

## Errors

Raises `pluss::Error` when the ragged policy has `Domain::Exact` and the tracks have different lengths, and when the registry was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- The three overloads: default, with an axis, with options
- Every track of the options (see the table), one by one, with the ragged policy settings that change a reduction
- Missing values left out and kept
- A track that is not numbers (left out)
- An error and an undefined registry

### Example 1

The standard deviation of each track: one value for every track.

<!-- example: scribble/reference/registry/std_1.cpp -->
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
  std::cout << data.std() << "\n";
  return 0;
}
```

Output

```text
0  1.290994449
1  12.90994449
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks: one value for every state.

<!-- example: scribble/reference/registry/std_2.cpp -->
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
  std::cout << data.std(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
2  18.38477631
3  26.87005769
ptype: Series
```
<!-- /example -->

### Example 3

A track that is not numbers is left out of the result.

<!-- example: scribble/reference/registry/std_3.cpp -->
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
  std::cout << data.std() << "\n";
  return 0;
}
```

Output

```text
0  1.290994449
ptype: Series
```
<!-- /example -->

### Example 4

A track that is not numbers is left out across tracks too.

<!-- example: scribble/reference/registry/std_4.cpp -->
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
  std::cout << data.std(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  NaN
3  NaN
ptype: Series
```
<!-- /example -->

### Example 5

A missing value is left out by default.

<!-- example: scribble/reference/registry/std_5.cpp -->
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
  std::cout << data.std() << "\n";
  return 0;
}
```

Output

```text
0  1
1  12.90994449
ptype: Series
```
<!-- /example -->

### Example 6

`unbiased` false divides by n, not n-1.

<!-- example: scribble/reference/registry/std_6.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.unbiased = false;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  1.118033989
1  11.18033989
ptype: Series
```
<!-- /example -->

### Example 7

With `skipnull` false, a missing value makes the result missing.

<!-- example: scribble/reference/registry/std_7.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.skipnull = false;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  12.90994449
ptype: Series
```
<!-- /example -->

### Example 8

Across tracks of different lengths, each state uses the tracks that have it.

<!-- example: scribble/reference/registry/std_8.cpp -->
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
  std::cout << data.std(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
2  NaN
3  NaN
ptype: Series
```
<!-- /example -->

### Example 9

`Domain::Shortest` keeps only the states every track has.

<!-- example: scribble/reference/registry/std_9.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->domain = pluss::mic::Policy::Domain::Shortest;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
ptype: Series
```
<!-- /example -->

### Example 10

`Absent::Fill` pads the shorter track with a value, so every state has every track.

<!-- example: scribble/reference/registry/std_10.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->absent = pluss::mic::Policy::Absent::Fill;
  options.ragged->fill = pluss::mic::FillValue(0.0);
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
2  2.828427125
3  1.414213562
ptype: Series
```
<!-- /example -->

### Example 11

`Matching::Tail` lines the tracks up from their last states.

<!-- example: scribble/reference/registry/std_11.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->alignment = pluss::mic::Policy::Matching::Tail;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  4.242640687
3  12.72792206
ptype: Series
```
<!-- /example -->

### Example 12

`Absent::Null` makes the result missing where a track has run out.

<!-- example: scribble/reference/registry/std_12.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->absent = pluss::mic::Policy::Absent::Null;
  options.ragged->nulls = pluss::mic::Policy::Nulls::Propagate;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 13

`min_support` needs that many tracks at a state.

<!-- example: scribble/reference/registry/std_13.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->min_support = 2;
  std::cout << data.std(options) << "\n";
  return 0;
}
```

Output

```text
0  4.949747468
1  13.43502884
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 14

An error: `Domain::Exact` refuses tracks of different lengths.

<!-- example: scribble/reference/registry/std_14.cpp -->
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
  pluss::scribble::RegistryReduceOptions options;
  options.axis = pluss::scribble::Axis::Field;
  options.ragged = pluss::mic::Policy::Ragged::defaults(pluss::mic::Policy::Operation::Reduce);
  options.ragged->domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.std(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: Registry reduction: slots must have equal length but 'visits' has 2 records and 'score' has 4
```
<!-- /example -->

### Example 15

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/std_15.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.std() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std: Registry::std: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): a related reduction
- [`mean`](mean.md): a related reduction
- [`min`](min.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stats.html">
    <span class="label">Previous</span>
    <span class="title">stats</span>
  </a>
  <a class="next-link" href="sub.html">
    <span class="label">Next</span>
    <span class="title">sub</span>
  </a>
</div>
