<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 318ec3ef2170 -->

# Slot::asinh

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::asinh() const
pluss::scribble::Slot pluss::scribble::Slot::asinh(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the inverse hyperbolic sine, `asinh(x) = ln(x + √(x² + 1))`, to every element. It is defined for every real number and is an odd function, so `asinh(-x)` is `-asinh(x)`. It leaves the slot you call it on alone and returns a new one; there is no in-place form.

- Every present cell must be a number; a whole-number slot is read as `Float64`.
- Every finite value has a result; infinity stays infinity with its sign.
- A null stays null.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells pass through unchanged. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

A new `Slot` of the same length. Each present value is replaced by its result; each null stays null. With a policy, the cells the policy leaves out are returned unchanged.

## Errors

Raises `pluss::Error` when a cell is not a number, because every present cell must be numeric: pass `pluss::scribble::Policy::series_only` to work on the number cells of a mixed slot and leave the others as they are. It also raises when the slot has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a mixed slot that is refused (Example 4), and `Policy::series_only` on the same mixed slot (Example 5).

### Example 1

Inverse hyperbolic sines of a few values.

<!-- example: scribble/reference/slot/asinh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-1.0, 0.0, 1.0, 10.0}));
  out.writeln(data.asinh().tabelize());
  return 0;
}
```

Output

```text
0  -0.881373587
1  0
2  0.881373587
3  2.99822295
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: scribble/reference/slot/asinh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.asinh().tabelize());
  return 0;
}
```

Output

```text
0  0.881373587
1  1.443635475
2  NULL
3  2.094712547
ptype: Series
```
<!-- /example -->

### Example 3

A negative value mirrors the positive one, and zero is its own result.

<!-- example: scribble/reference/slot/asinh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-5.0, 0.0, 5.0}));
  out.writeln(edge.asinh().tabelize());
  return 0;
}
```

Output

```text
0  -2.312438341
1  0
2  2.312438341
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/asinh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-1.0, "text", 0.0});
  try {
    out.writeln(mixed.asinh().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Slot::asinh: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/asinh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-1.0, "text", 0.0});
  const auto result = mixed.asinh(pluss::scribble::Policy::series_only);
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
-0.881373587019543
text
0
```
<!-- /example -->

## See Also

- [`sinh`](sinh.md): the function this one inverts
