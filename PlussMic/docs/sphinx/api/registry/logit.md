<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 29ab29f4d3f0 -->

# Registry::logit

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::Registry::logit() const
pluss::scribble::Registry pluss::scribble::Registry::logit(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Returns the log-odds `ln(p / (1 − p))` of every element. It inverts [`sigmoid`](sigmoid.md): it turns a probability between 0 and 1 into a value on the whole real line. It leaves the registry you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/logit.md) method, applied to every number.

- Every number track is worked on, cell by cell; a whole-number number track is read as `Float64`.
- 0 gives `-Inf` and 1 gives `Inf`; a value outside 0 to 1 gives `NaN`.
- A whole-number column is read as `Float64`.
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

The log-odds of a few probabilities; `0.5` is even odds, so its result is 0. A text column rides along unchanged.

<!-- example: scribble/reference/registry/logit_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"x", Slot(pluss::make_series({0.1, 0.5, 0.9}))},
      {"name", Slot(pluss::make_note({"a", "b", "c"}))},
  });
  const auto result = data.logit();
  out.writeln(result.tracks("x").tabelize());
  out.writeln(result.tracks("name").tabelize());
  return 0;
}
```

Output

```text
0  -2.197224577
1  0
2  2.197224577
Name: x, ptype: Series

0  a
1  b
2  c
Name: name, ptype: Note
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: scribble/reference/registry/logit_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"n", Slot(pluss::make_series(std::vector<std::int64_t>{0, 1, 1, 2}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  const auto result = data.logit();
  out.writeln(result.tracks("n").tabelize());
  return 0;
}
```

Output

```text
0  -inf
1  inf
2  NULL
3  NaN
Name: n, ptype: Series
```
<!-- /example -->

### Example 3

The ends of the range give infinity and a value outside it gives `NaN`.

<!-- example: scribble/reference/registry/logit_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({
      {"edge", Slot(pluss::make_series({0.0, 0.5, 1.0, 1.5}))},
  });
  const auto result = data.logit();
  out.writeln(result.tracks("edge").tabelize());
  return 0;
}
```

Output

```text
0  -inf
1  0
2  inf
3  NaN
Name: edge, ptype: Series
```
<!-- /example -->

### Example 4

An error: a registry with a mixed track is refused under the default policy.

<!-- example: scribble/reference/registry/logit_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({0.1, "text", 0.5})}});
  try {
    out.writeln(data.logit());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Registry::logit: track 'm' holds cells of more than one kind; choose a kinds policy (Registry::kinds(...) or the overload that takes one, e.g. Policy::series_only)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed track and keeps the text.

<!-- example: scribble/reference/registry/logit_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using pluss::scribble::Registry;
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Registry({{"m", Slot::mix({0.1, "text", 0.5})}});
  const auto result = data.logit(pluss::scribble::Policy::series_only).tracks("m");
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
-2.197224577336219
text
0
```
<!-- /example -->

## See Also

- [`sigmoid`](sigmoid.md): the inverse of this function
