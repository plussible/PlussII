<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 19697b85a2e4 -->

# Slot::window

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::window(std::int64_t width, pluss::table::ShelfWindowOp op, std::int64_t min_periods = 1) const
pluss::scribble::Slot pluss::scribble::Slot::window(std::int64_t width, pluss::table::ShelfWindowOp op, std::int64_t min_periods, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Computes a statistic over a sliding window that ends at each position.

## Parameters

| Parameter | Meaning |
|---|---|
| `width` | How many positions each window covers, counting the current one. |
| `op` | What is computed: `RollingSum`, `RollingMean`, `RollingMin` or `RollingMax`, from `pluss::table::ShelfWindowOp`. |
| `min_periods` | The fewest present values a window needs (default 1). |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells are kept where they are. |

## Returns

A new `Slot` with the length of the slot.

## Errors

Raises `pluss::Error` for a width that is not positive, for text, and when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

Every operation over a window of two positions: sum, mean, smallest and largest.

<!-- example: scribble/reference/slot/window_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "RollingSum\n" << data.window(2, pluss::table::ShelfWindowOp::RollingSum) << "\n";
  std::cout << "RollingMean\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMean) << "\n";
  std::cout << "RollingMin\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMin) << "\n";
  std::cout << "RollingMax\n" << data.window(2, pluss::table::ShelfWindowOp::RollingMax) << "\n";
  return 0;
}
```

Output

```text
RollingSum
0  3
1  4
2  5
3  5
4  6
ptype: Series

RollingMean
0  3
1  2
2  2.5
3  2.5
4  3
ptype: Series

RollingMin
0  3
1  1
2  1
3  1
4  1
ptype: Series

RollingMax
0  3
1  3
2  4
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 2

`min_periods` leaves a position missing until its window holds that many values.

<!-- example: scribble/reference/slot/window_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.window(3, pluss::table::ShelfWindowOp::RollingSum, 3) << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  8
3  6
4  10
ptype: Series
```
<!-- /example -->

### Example 3

Missing values are not counted.

<!-- example: scribble/reference/slot/window_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.window(2, pluss::table::ShelfWindowOp::RollingSum) << "\n";
  std::cout << data.window(2, pluss::table::ShelfWindowOp::RollingSum, 2) << "\n";
  return 0;
}
```

Output

```text
0  3
1  3
2  4
3  5
4  1
ptype: Series

0  NULL
1  NULL
2  NULL
3  5
4  NULL
ptype: Series
```
<!-- /example -->

### Example 4

A mixed slot needs the number cells named.

<!-- example: scribble/reference/slot/window_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.window(2, pluss::table::ShelfWindowOp::RollingSum, 1, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  3
1  fig
2  4
3  apple
4  5
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 5

An error: the width must be positive.

<!-- example: scribble/reference/slot/window_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.window(0, pluss::table::ShelfWindowOp::RollingSum) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "window: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
window: Slot::window: window must be > 0
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="weigh.html">
    <span class="label">Previous</span>
    <span class="title">weigh</span>
  </a>
</div>
