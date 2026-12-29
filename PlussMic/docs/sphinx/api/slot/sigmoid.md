<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bf2ab1bd639 -->

# Slot::sigmoid

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::sigmoid() const
pluss::scribble::Slot pluss::scribble::Slot::sigmoid(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Applies the logistic function, `1 / (1 + e^(−x))`, to every element. It maps every real number into the interval 0 to 1 and is 0.5 at 0. It leaves the slot you call it on alone and returns a new one; there is no in-place form.

- Every present cell must be a number; a whole-number slot is read as `Float64`.
- Large positive values approach 1 and large negative values approach 0 without overflowing.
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

The logistic function of a few values.

<!-- example: scribble/reference/slot/sigmoid_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({-2.0, 0.0, 2.0}));
  out.writeln(data.sigmoid().tabelize());
  return 0;
}
```

Output

```text
0  0.119202922
1  0.5
2  0.880797078
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: scribble/reference/slot/sigmoid_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{0, 3, 6, 7}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.sigmoid().tabelize());
  return 0;
}
```

Output

```text
0  0.5
1  0.9525741268
2  NULL
3  0.9990889488
ptype: Series
```
<!-- /example -->

### Example 3

Far from zero the result saturates at the ends of its range.

<!-- example: scribble/reference/slot/sigmoid_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto edge = Slot(pluss::make_series({-20.0, 0.0, 20.0}));
  out.writeln(edge.sigmoid().tabelize());
  return 0;
}
```

Output

```text
0  2.061153618e-09
1  0.5
2  0.9999999979
ptype: Series
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/sigmoid_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-2.0, "text", 0.0});
  try {
    out.writeln(mixed.sigmoid().tabelize());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Slot::sigmoid: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` works on the number cells of the mixed slot and leaves the text cell as it is.

<!-- example: scribble/reference/slot/sigmoid_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({-2.0, "text", 0.0});
  const auto result = mixed.sigmoid(pluss::scribble::Policy::series_only);
  out.writeln(result.slice(0, 1).value().to_dbl());
  out.writeln(result.slice(1, 2).value().to_str());
  out.writeln(result.slice(2, 3).value().to_dbl());
  return 0;
}
```

Output

```text
0.11920292202211755
text
0.5
```
<!-- /example -->

## See Also

- [`logit`](logit.md): the inverse of this function
