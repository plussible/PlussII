<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c825dc3705b4 -->

# Slot::describe

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::describe(bool render = false) const
pluss::scribble::Slot pluss::scribble::Slot::describe(bool render, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Summarises the values. For numbers the cells are, in order: count, mean, standard deviation, minimum, lower quartile, median, upper quartile and maximum. For text: count, number of different values, most frequent value and its frequency. A slot carries no case labels; a `Stream` shows the name beside each number.

## Parameters

| Parameter | Meaning |
|---|---|
| `render` | True also prints the summary; false by default. |
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A `Slot` of statistics.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Count, mean and spread of numbers.

<!-- example: scribble/reference/slot/describe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
0  5
1  2.8
2  1.788854382
3  1
4  1
5  3
6  4
7  5
Name: value, ptype: Series
```
<!-- /example -->

### Example 2

Missing values are left out.

<!-- example: scribble/reference/slot/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
0  2
1  3.5
2  0.7071067812
3  3
4  3.25
5  3.5
6  3.75
7  4
Name: value, ptype: Series
```
<!-- /example -->

### Example 3

Text gets a different summary.

<!-- example: scribble/reference/slot/describe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.describe() << "\n";
  return 0;
}
```

Output

```text
0  3
1  2
2  fig
3  2
Name: value, ptype: Note
```
<!-- /example -->

### Example 4

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.describe(false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  2
1  2
2  0.7071067812
3  1.5
4  1.75
5  2
6  2.25
7  2.5
Name: value, ptype: Series
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/describe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.describe() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: Slot::describe: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`info`](info.md): size and type
- [`mean`](mean.md): one statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="distinct.html">
    <span class="label">Next</span>
    <span class="title">distinct</span>
  </a>
</div>
