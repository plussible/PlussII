<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 92f30cbde544 -->

# Slot::reciprocal

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::reciprocal() const
pluss::scribble::Slot pluss::scribble::Slot::reciprocal(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Returns `1 / x` for every element. It inverts a column without writing a division. It leaves the slot you call it on alone and returns a new one; there is no in-place form.

- Every present cell must be a number; a whole-number slot is read as `Float64`.
- Zero gives `Inf` (or `-Inf` for a negative zero); it never throws.
- A whole-number column is read as `Float64`, so the reciprocal of `4` is 0.25, not 0.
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

Reciprocals of a few values.

<!-- example: scribble/reference/slot/reciprocal_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({0.5, 2.0, -4.0, 10.0}));
  out.writeln(data.reciprocal().tabelize());
  return 0;
}
```

Output

```text
0  2
1  0.5
2  -0.25
3  0.1
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: scribble/reference/slot/reciprocal_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{2, 4, 8, 9}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.reciprocal().tabelize());
  return 0;
}
```

Output

```text
0  0.5
1  0.25
2  NULL
3  0.1111111111
ptype: Series
```
<!-- /example -->

### Example 3

Zero has no reciprocal and gives infinity.

<!-- example: scribble/reference/slot/reciprocal_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({0.0, 0.5, -4.0}));
  out.writeln(edge.reciprocal().tabelize());
  return 0;
}
```

Output

```text
0  inf
1  2
2  -0.25
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/reciprocal_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({0.5, "text", 2.0});
  try {
    out.writeln(mixed.reciprocal().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Slot::reciprocal: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/reciprocal_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({0.5, "text", 2.0});
  const auto result = mixed.reciprocal(pluss::scribble::Policy::series_only);
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
2
text
0.5
```
<!-- /example -->

## See Also

- [`div`](div.md): division by a scalar or another shelf
