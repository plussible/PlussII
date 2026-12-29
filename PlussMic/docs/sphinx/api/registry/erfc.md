<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6fd9436d38fb -->

# Registry::erfc

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::erfc() const
pluss::scribble::Registry pluss::scribble::Registry::erfc(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the complementary error function, `erfc(x) = 1 − erf(x)`, to every element. Use it for large `x`, where `1 − erf(x)` would lose its digits to rounding. It leaves the registry you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/erfc.md) method, applied to every number.

- Every number track is worked on, cell by cell; a whole-number number track is read as `Float64`.
- The result runs from 2 down to 0 and is 1 at 0.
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

The complementary error function of a few values. A text column rides along unchanged.

<!-- example: scribble/reference/registry/erfc_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({-1.0, 0.0, 0.5, 2.0}))},
      {"name", Slot(pluss::make_note({"a", "b", "c", "d"}))},
  });
  const auto result = data.erfc();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
```

Output

```text
0  1.842700793
1  1
2  0.4795001222
3  0.004677734981
Name: x, ptype: Series

0  a
1  b
2  c
3  d
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: scribble/reference/registry/erfc_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"n", Slot(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.erfc();
  out.writeln(result.tracks("n").tabelize());
  return 0;
}
```

Output

```text
0  1
1  0.1572992071
2  NULL
3  2.2090497e-05
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

For a large value the result keeps small digits that `1 - erf(x)` would round to zero.

<!-- example: scribble/reference/registry/erfc_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({-3.0, 0.0, 3.0, 10.0}))},
  });
  const auto result = data.erfc();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
```

Output

```text
0  1.99997791
1  1
2  2.2090497e-05
3  2.088487584e-45
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a registry with a mixed track is refused under the default policy.

<!-- example: scribble/reference/registry/erfc_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({-1.0, "text", 0.0})}});
  try {
    out.writeln(data.erfc());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Registry::erfc: track 'm' holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed track and keeps the text.

<!-- example: scribble/reference/registry/erfc_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({-1.0, "text", 0.0})}});
  const auto result = data.erfc(pluss::scribble::Policy::series_only).tracks("m");
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
1.8427007929497148
text
1
```
<!-- /example -->

## See Also

- [`erf`](erf.md): the function this one complements
