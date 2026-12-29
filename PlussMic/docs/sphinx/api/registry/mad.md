<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 48f16473934d -->

# Registry::mad

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Registry::mad(pluss::scribble::Axis axis = pluss::scribble::Axis::State, bool skipnull = true) const
pluss::scribble::Slot pluss::scribble::Registry::mad(pluss::scribble::Axis axis, bool skipnull, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The median absolute deviation: the median of the distances of every present value from their median. It measures spread like `std`, but one extreme value cannot move it, because a median ignores how far the largest value lies. Missing values are left out first, as in `median`. The result is computed in `Float64`.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::State` (default) reduces each track; `Axis::Field` reduces across the tracks at each state. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |
| `kinds` | Which cells of a mixed track take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed track. |

## Returns

A `Slot` of `Float64`: one value for each number track with the default axis, one value for each state with `Axis::Field`.

## Errors

Raises `pluss::Error` when a track of mixed cells is reduced without a policy that names its number cells, and when the registry was declared without a value.

## Practical Examples

Checklist: two number columns (Example 1), the other axis (Example 2), missing values with `skipnull` true and false (Example 3), the refused input and the policy (Example 5).

### Example 1

Two number tracks: each is reduced to its median absolute deviation, and the outlier does not move the first.

<!-- example: scribble/reference/registry/mad_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad().tabelize());
  return 0;
}
```

Output

```text
0  1
1  10
ptype: Series
```
<!-- /example -->

### Example 2

With `Axis::Field` the deviation is taken across the tracks at each state.

<!-- example: scribble/reference/registry/mad_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad(pluss::scribble::Axis::Field).tabelize());
  return 0;
}
```

Output

```text
0  4.5
1  9
2  13.5
3  18
4  25
ptype: Series
```
<!-- /example -->

### Example 3

A missing value is skipped by default; with `skipnull` false it makes its result missing.

<!-- example: scribble/reference/registry/mad_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Slot(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false}))},
  });
  out.writeln("skipped:");
  out.writeln(data.mad().tabelize());
  out.writeln("kept:");
  out.writeln(data.mad(pluss::scribble::Axis::State, false).tabelize());
  return 0;
}
```

Output

```text
skipped:
0  1
1  10
ptype: Series

kept:
0  1
1  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a track of mixed cells is refused under the default policy.

<!-- example: scribble/reference/registry/mad_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 2.0, 3.0})}});
  try {
    out.writeln(data.mad().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Registry::mad: track 'm': holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 5

`Policy::series_only` takes the number cells of the mixed track and leaves the text out.

<!-- example: scribble/reference/registry/mad_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 2.0, 3.0, 4.0, 100.0})}});
  out.writeln(data.mad(pluss::scribble::Axis::State, true, pluss::scribble::Policy::series_only).tabelize());
  return 0;
}
```

Output

```text
0  1
ptype: Series
```
<!-- /example -->

## See Also

- [`median`](median.md): the middle value this one measures from.
- [`std`](std.md): the spread that extreme values do move.
