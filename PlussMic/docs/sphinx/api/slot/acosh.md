<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5ba4f5118a28 -->

# Slot::acosh

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::acosh() const
pluss::scribble::Slot pluss::scribble::Slot::acosh(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the inverse hyperbolic cosine, `acosh(x) = ln(x + √(x² − 1))`, to every element. It is defined for `x ≥ 1`. It leaves the slot you call it on alone and returns a new one; there is no in-place form.

- Every present cell must be a number; a whole-number slot is read as `Float64`.
- A value below 1 gives `NaN`; exactly 1 gives 0. It never throws on a value outside the function's domain.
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

Inverse hyperbolic cosines of values from 1 upwards.

<!-- example: scribble/reference/slot/acosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({1.0, 2.0, 10.0}));
  out.writeln(data.acosh().tabelize());
  return 0;
}
```

Output

```text
0  0
1  1.316957897
2  2.993222846
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: scribble/reference/slot/acosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.acosh().tabelize());
  return 0;
}
```

Output

```text
0  0
1  2.29243167
2  NULL
3  2.993222846
ptype: Series
```
<!-- /example -->

### Example 3

A value below 1 has no real result and becomes `NaN`; 1 gives 0.

<!-- example: scribble/reference/slot/acosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({0.5, 1.0, 10.0}));
  out.writeln(edge.acosh().tabelize());
  return 0;
}
```

Output

```text
0  NaN
1  0
2  2.993222846
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/acosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0});
  try {
    out.writeln(mixed.acosh().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Slot::acosh: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/acosh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0});
  const auto result = mixed.acosh(pluss::scribble::Policy::series_only);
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
