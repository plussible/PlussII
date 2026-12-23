<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dbaacf46badd -->

# Axel::std_depth

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Axel::std_depth(const pluss::scribble::AxelDepthReduceOptions& options = {}) const
```

## What It Does

Gives the standard deviation, track by track, of the states of every registry. A position held by one registry only has no deviation and is missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | An `AxelDepthReduceOptions`; its fields are listed below. |

### AxelDepthReduceOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `fields` | `AxelFieldDomain` | `Outer` | Which tracks the result has. `Outer` keeps every track seen at any depth; `Inner` keeps the tracks present at every depth; `Left` uses the first registry's tracks and `Right` the last one's; `Strict` requires the same tracks in the same order at every depth. |
| `matching` | `AxelDepthMatching` | `Auto` | How states at different depths are said to be the same observation. `Position` matches by place, `Label` by state label, `Auto` uses labels when every registry has them for the track and positions when none does. |
| `states` | `RegistryReduceOptions` | `axis = Axis::Field` | The reduction applied to the observations of one track across depth: `skipnull`, `unbiased` and the ragged settings as for [`Registry::sum`](../registry/sum.md). Its `axis` must stay `Axis::Field`. |

## Returns

A `Registry`: one track for each track kept by `options.fields`, holding the reduction across depth of that track's states.

## Errors

Raises `pluss::Error` when the axel has no registries, when `fields` is `Strict` and the registries' tracks differ, when `matching` is `Label` and a track is not labelled at every depth, when `matching` is `Auto` and only some depths label a track, when `states.axis` is not `Axis::Track`, and when the axel was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Default options
- Every `AxelFieldDomain` value (Outer, Inner, Left, Right, Strict)
- Both `AxelDepthMatching` values besides Auto (Position, Label)
- Ragged dates
- Missing values with `skipnull` true and false
- Errors: strict tracks, label matching, no registries, undefined axel
- `unbiased`

### Example 1

The standard deviation across the two dates, state by state.

<!-- example: scribble/reference/axel/std_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [0.7071067812, 4.242640687, 2.121320344]
visits | Series | 3      | [21.21320344, 21.21320344, 21.21320344]
========================================================================================================================
```
<!-- /example -->

### Example 2

Dates of different lengths: each position uses the dates that have it.

<!-- example: scribble/reference/axel/std_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}, {"qty", Slot(pluss::make_series({1.0, 1.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0, 5.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0, 2.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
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
price | Series | 3      | [1.414213562, 1.414213562, NaN]
qty   | Series | 3      | [0.7071067812, 0.7071067812, NaN]
========================================================================================================================
```
<!-- /example -->

### Example 3

A track found at one depth only is kept by default (`AxelFieldDomain::Outer`).

<!-- example: scribble/reference/axel/std_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
price | Series | 2      | [1.414213562, 1.414213562]
qty   | Series | 2      | [NaN, NaN]
========================================================================================================================
```
<!-- /example -->

### Example 4

`AxelFieldDomain::Inner` keeps only the tracks every date has.

<!-- example: scribble/reference/axel/std_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.fields = pluss::scribble::AxelFieldDomain::Inner;
  std::cout << data.std_depth(options) << "\n";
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
price | Series | 2      | [1.414213562, 1.414213562]
========================================================================================================================
```
<!-- /example -->

### Example 5

`AxelFieldDomain::Left` takes the tracks of the first date, `AxelFieldDomain::Right` those of the last.

<!-- example: scribble/reference/axel/std_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.fields = pluss::scribble::AxelFieldDomain::Left;
  std::cout << data.std_depth(options) << "\n";
  options.fields = pluss::scribble::AxelFieldDomain::Right;
  std::cout << data.std_depth(options) << "\n";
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
price | Series | 2      | [1.414213562, 1.414213562]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
price | Series | 2      | [1.414213562, 1.414213562]
qty   | Series | 2      | [NaN, NaN]
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: `AxelFieldDomain::Strict` refuses dates whose tracks differ.

<!-- example: scribble/reference/axel/std_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}),
      Registry({{"price", Slot(pluss::make_series({3.0, 4.0}))}, {"qty", Slot(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.fields = pluss::scribble::AxelFieldDomain::Strict;
  try {
    std::cout << data.std_depth(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Axel depth reduction: strict field alignment requires identical fields and order
```
<!-- /example -->

### Example 7

`AxelDepthMatching::Position` matches states by place.

<!-- example: scribble/reference/axel/std_depth_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.matching = pluss::scribble::AxelDepthMatching::Position;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [0.7071067812, 4.242640687, 2.121320344]
visits | Series | 3      | [21.21320344, 21.21320344, 21.21320344]
========================================================================================================================
```
<!-- /example -->

### Example 8

`AxelDepthMatching::Label` matches states by their labels, so states line up even when the order differs.

<!-- example: scribble/reference/axel/std_depth_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0}))}}).labels().set(pluss::make_note({"x", "y"})),
      Registry({{"price", Slot(pluss::make_series({20.0, 10.0}))}}).labels().set(pluss::make_note({"y", "x"})),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.matching = pluss::scribble::AxelDepthMatching::Label;
  std::cout << data.std_depth(options) << "\n";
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
price | Series | 2      | [6.363961031, 12.72792206]
========================================================================================================================
```
<!-- /example -->

### Example 9

An error: label matching needs labels on every date.

<!-- example: scribble/reference/axel/std_depth_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.matching = pluss::scribble::AxelDepthMatching::Label;
  try {
    std::cout << data.std_depth(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Axel depth reduction: label matching requires labels on every participating slice
```
<!-- /example -->

### Example 10

A missing value is left out by default; with `states.skipnull` false it makes the result missing.

<!-- example: scribble/reference/axel/std_depth_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"price", Slot(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      Registry({{"price", Slot(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  pluss::scribble::AxelDepthReduceOptions options;
  options.states.skipnull = false;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
price | Series | 3      | [2.121320344, NaN, 2.121320344]
========================================================================================================================

========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
price | Series | 3      | [2.121320344, NULL, 2.121320344]
========================================================================================================================
```
<!-- /example -->

### Example 11

`states.unbiased` false divides by n, not n-1.

<!-- example: scribble/reference/axel/std_depth_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::scribble::AxelDepthReduceOptions options;
  options.states.unbiased = false;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 3      | [0.5, 3, 1.5]
visits | Series | 3      | [15, 15, 15]
========================================================================================================================
```
<!-- /example -->

### Example 12

An error: an axel with no registries.

<!-- example: scribble/reference/axel/std_depth_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  try {
    std::cout << data.std_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Axel depth reduction: no registries
```
<!-- /example -->

### Example 13

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/std_depth_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.std_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Axel depth reduction: axel undefined
```
<!-- /example -->

## See Also

- [`sum_depth`](sum_depth.md): another reduction across depth
- [`mean_depth`](mean_depth.md): another reduction across depth
- [`min_depth`](min_depth.md): another reduction across depth
- [`aggregate_depth`](aggregate_depth.md): a reduction of your own

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="squeeze.html">
    <span class="label">Previous</span>
    <span class="title">squeeze</span>
  </a>
  <a class="next-link" href="sum_depth.html">
    <span class="label">Next</span>
    <span class="title">sum_depth</span>
  </a>
</div>
