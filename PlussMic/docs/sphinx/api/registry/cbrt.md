<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5a606fad1662 -->

# Registry::cbrt

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::cbrt() const
pluss::scribble::Registry pluss::scribble::Registry::cbrt(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the cube root to every element. Unlike a power with the exponent `1/3`, it accepts a negative number and keeps its sign, so the cube root of `-8` is `-2`. It leaves the registry you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/cbrt.md) method, applied to every number.

- Every number track is worked on, cell by cell; a whole-number number track is read as `Float64`.
- Zero gives 0; a `NaN` input gives `NaN`.
- A missing value stays missing.
- A track that is not a number is kept as it is; a track of mixed cells is refused unless a policy names the number cells.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed field take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells pass through unchanged. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed field. |

## Returns

A new `Registry` with the same tracks and the same length. The original is unchanged.

## Errors

Raises `pluss::Error` when the registry was declared without a value, or when a track of mixed cells is worked on without a policy that names its number cells.

## Practical Examples

Checklist: two kinds of feature (Example 1), whole numbers with a missing value (Example 2), the edge of the domain (Example 3), a mixed track that is refused (Example 4), and `Policy::series_only` (Example 5).

### Example 1

Cube roots of perfect cubes. A text column rides along unchanged.

<!-- example: scribble/reference/registry/cbrt_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Slot(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
```

Output

```text
0  -3
1  -2
2  0
3  2
4  3
Name: x, ptype: Series

0  a
1  b
2  c
3  d
4  e
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: scribble/reference/registry/cbrt_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"n", Slot(pluss::make_series(std::vector<std::int64_t>{1, 8, 64, 65}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.tracks("n").tabelize());
  return 0;
}
```

Output

```text
0  1
1  2
2  NULL
3  4.020725759
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

A negative number has a real cube root, and the result is not a whole number when the input is not a cube.

<!-- example: scribble/reference/registry/cbrt_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({-10.0, 0.0, 2.0}))},
  });
  const auto result = data.cbrt();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
```

Output

```text
0  -2.15443469
1  0
2  1.25992105
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a registry with a mixed track is refused under the default policy.

<!-- example: scribble/reference/registry/cbrt_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({-27.0, "text", -8.0})}});
  try {
    out.writeln(data.cbrt());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Registry::cbrt: track 'm' holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed track and keeps the text.

<!-- example: scribble/reference/registry/cbrt_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({-27.0, "text", -8.0})}});
  const auto result = data.cbrt(pluss::scribble::Policy::series_only).tracks("m");
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
-3
text
-2
```
<!-- /example -->

## See Also

- [`pow`](pow.md): a power with any exponent
