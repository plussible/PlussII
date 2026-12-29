<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 103e3725e5bf -->

# Slot::mad

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotValue pluss::scribble::Slot::mad() const
pluss::scribble::SlotValue pluss::scribble::Slot::mad(const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

The median absolute deviation: the median of the distances of every present value from their median. It measures spread like `std`, but one extreme value cannot move it, because a median ignores how far the largest value lies. Missing values are left out first, as in `median`. The result is computed in `Float64`.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only`, `pluss::scribble::Policy::note_only`, `pluss::scribble::Policy::timeline_only` or `pluss::scribble::Policy::duration_only`. The other cells are left out. `pluss::scribble::Policy::strict`, the behaviour without this argument, refuses a mixed slot. |

## Returns

`SlotValue`, a single value. Read it with `to_dbl()`. The result is a floating number.

## Errors

Raises `pluss::Error` when a cell is not a number and no policy names the number cells, when there is no present value to work on, and when the slot was declared without a value.

## Practical Examples

Checklist: values with one extreme value (Example 1), whole numbers with a null (Example 2), identical values (Example 3), a mixed slot that is refused (Example 4), and `Policy::series_only` on the same kind of slot (Example 5).

### Example 1

Four values near each other and one far away: the deviation reflects the four, not the outlier.

<!-- example: scribble/reference/slot/mad_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto data = Slot(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}));
  out.writeln(data.mad().to_dbl());
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 2

The null position holds the value 50 underneath, and it is left out.

<!-- example: scribble/reference/slot/mad_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto counts = Slot(pluss::make_series(std::vector<std::int64_t>{1, 2, 50, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
  out.writeln(counts.mad().to_dbl());
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

When every value is the same there is no spread.

<!-- example: scribble/reference/slot/mad_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto same = Slot(pluss::make_series({7.0, 7.0, 7.0}));
  out.writeln(same.mad().to_dbl());
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: a slot that mixes numbers and text is refused unless the number cells are chosen.

<!-- example: scribble/reference/slot/mad_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0, 3.0});
  try {
    out.writeln(mixed.mad().to_dbl());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Slot::mad: every non-null cell must be numeric Series (pass pluss::scribble::Policy::series_only to use only the number cells of a mixed Slot)
```
<!-- /example -->

### Example 5

`Policy::series_only` takes the number cells of the mixed slot, and the text cell is left out.

<!-- example: scribble/reference/slot/mad_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::scribble::Slot;
  pluss::tils::OutputEngine out;
  const auto mixed = Slot::mix({1.0, "text", 2.0, 3.0, 4.0, 100.0});
  out.writeln(mixed.mad(pluss::scribble::Policy::series_only).to_dbl());
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

## See Also

- [`median`](median.md): the middle value this one measures from.
- [`std`](std.md): the spread that extreme values do move.
