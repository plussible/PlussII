<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 07bf6d8c3f06 -->

# Registry::acosh

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::acosh() const
pluss::scribble::Registry pluss::scribble::Registry::acosh(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the inverse hyperbolic cosine, `acosh(x) = ln(x + √(x² − 1))`, to every element. It is defined for `x ≥ 1`. It leaves the registry you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/acosh.md) method, applied to every number.

- Every number track is worked on, cell by cell; a whole-number number track is read as `Float64`.
- A value below 1 gives `NaN`; exactly 1 gives 0. It never throws on a value outside the function's domain.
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

Inverse hyperbolic cosines of values from 1 upwards. A text column rides along unchanged.

<!-- example: scribble/reference/registry/acosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({1.0, 2.0, 10.0}))},
      {"name", Slot(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.acosh();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
```

Output

```text
0  0
1  1.316957897
2  2.993222846
Name: x, ptype: Series

0  a
1  b
2  c
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: scribble/reference/registry/acosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"n", Slot(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.acosh();
  out.writeln(result.tracks("n").tabelize());
  return 0;
}
```

Output

```text
0  0
1  2.29243167
2  NULL
3  2.993222846
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

A value below 1 has no real result and becomes `NaN`; 1 gives 0.

<!-- example: scribble/reference/registry/acosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({0.5, 1.0, 10.0}))},
  });
  const auto result = data.acosh();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
```

Output

```text
0  NaN
1  0
2  2.993222846
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a registry with a mixed track is refused under the default policy.

<!-- example: scribble/reference/registry/acosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 2.0})}});
  try {
    out.writeln(data.acosh());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Registry::acosh: track 'm' holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed track and keeps the text.

<!-- example: scribble/reference/registry/acosh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({1.0, "text", 2.0})}});
  const auto result = data.acosh(pluss::scribble::Policy::series_only).tracks("m");
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
0
text
1.3169578969248166
```
<!-- /example -->

## See Also

- [`cosh`](cosh.md): the function this one inverts
