<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ed9c675fd026 -->

# Registry::sum

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::sum() const
pluss::scribble::Slot pluss::scribble::Registry::sum(pluss::kindle::Axis axis) const
pluss::scribble::Slot pluss::scribble::Registry::sum(const RegistryReduceOptions& options) const
```

## What It Does

Adds up the numbers of each track, or of each state across tracks.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) reduces each track; `Axis::Field` reduces across the tracks at each state. |
| `options` | The same choices and more, as the tracks below |

### RegistryReduceOptions tracks

| Track | Type | Default | Effect and when to change it |
|---|---|---|---|
| `axis` | `Axis` | `State` | `State` gives one result per track; `Field` gives one result per state, reducing across the tracks. Change it to reduce the other way. |
| `skipnull` | `bool` | `true` | True leaves missing values out; false makes a result missing wherever a missing value took part. |
| `unbiased` | `bool` | `true` | For `var`, `std`, and the statistics built on them: true divides by n-1, false by n. |
| `ragged` | `std::optional<pluss::mic::Policy::Ragged>` | `none` | How states line up across tracks of different lengths: `domain`, `alignment`, `absent`, `nulls`, `min_support`, `fill` and the rest are listed on [`Registry::ragged`](ragged.md). Unset uses the policy the registry carries, else the agreed baseline: positions from the head, only existing valid values contribute. |
| `kinds` | `std::optional<pluss::scribble::Policy::Kinds>` | `none` | How a track that holds cells of more than one kind is read: `Strict` raises, `Only` reads one kind and `ByKind` handles each kind on its own. Unset uses the policy the registry carries. |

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

The sum of each track: one value for every track.

<!-- example: scribble/reference/registry/sum_1.cpp -->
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
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
0  10
1  100
ptype: Series
```
<!-- /example -->

### Example 2

Across the tracks: one value for every state.

<!-- example: scribble/reference/registry/sum_2.cpp -->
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
  std::cout << data.sum(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  34
3  42
ptype: Series
```
<!-- /example -->

### Example 3

A track that is not numbers is left out of the result.

<!-- example: scribble/reference/registry/sum_3.cpp -->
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
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
0  10
ptype: Series
```
<!-- /example -->

### Example 4

A track that is not numbers is left out across tracks too.

<!-- example: scribble/reference/registry/sum_4.cpp -->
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
  std::cout << data.sum(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 5

A missing value is left out by default.

<!-- example: scribble/reference/registry/sum_5.cpp -->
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
  std::cout << data.sum() << "\n";
  return 0;
}
```

Output

```text
0  9
1  100
ptype: Series
```
<!-- /example -->

### Example 6

With `skipnull` false, a missing value makes the result missing.

<!-- example: scribble/reference/registry/sum_6.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  100
ptype: Series
```
<!-- /example -->

### Example 7

Across tracks of different lengths, each state uses the tracks that have it.

<!-- example: scribble/reference/registry/sum_7.cpp -->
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
  std::cout << data.sum(pluss::scribble::Axis::Field) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 8

`Domain::Shortest` keeps only the states every track has.

<!-- example: scribble/reference/registry/sum_8.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
ptype: Series
```
<!-- /example -->

### Example 9

`Absent::Fill` pads the shorter track with a value, so every state has every track.

<!-- example: scribble/reference/registry/sum_9.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 10

`Matching::Tail` lines the tracks up from their last states.

<!-- example: scribble/reference/registry/sum_10.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  14
3  22
ptype: Series
```
<!-- /example -->

### Example 11

`Absent::Null` makes the result missing where a track has run out.

<!-- example: scribble/reference/registry/sum_11.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 12

`min_support` needs that many tracks at a state.

<!-- example: scribble/reference/registry/sum_12.cpp -->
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
  std::cout << data.sum(options) << "\n";
  return 0;
}
```

Output

```text
0  13
1  21
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 13

An error: `Domain::Exact` refuses tracks of different lengths.

<!-- example: scribble/reference/registry/sum_13.cpp -->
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
    std::cout << data.sum(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Registry reduction: slots must have equal length but 'visits' has 2 records and 'score' has 4
```
<!-- /example -->

### Example 14

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/sum_14.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
  try {
    std::cout << data.sum() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sum: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sum: Registry::sum: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mean`](mean.md): a related reduction
- [`min`](min.md): a related reduction
- [`max`](max.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sub.html">
    <span class="label">Previous</span>
    <span class="title">sub</span>
  </a>
  <a class="next-link" href="tabelize.html">
    <span class="label">Next</span>
    <span class="title">tabelize</span>
  </a>
</div>
