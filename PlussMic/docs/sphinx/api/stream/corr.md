<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bb4767d9bdaa -->

# Stream::corr

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
double pluss::kindle::Stream::corr(const pluss::kindle::Stream& other, pluss::table::ShelfCorrMethod method = pluss::table::ShelfCorrMethod::Pearson) const
```

## What It Does

How strongly two streams of numbers move together, from -1 (one rises as the other falls) to 1 (they rise together). `corr_with` gives the same number as a value that can be missing, and `covar` is the unscaled form.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The second stream. Positions are paired by label. |
| `method` | `pluss::table::ShelfCorrMethod::Pearson` (the default) measures how close the pairs are to a straight line; `Spearman` does the same on the order of the values; `KendallTau` counts pairs of positions that agree in direction. |

## Returns

A `double`, or NaN when there are fewer than two pairs or a column does not vary.

## Errors

Raises `pluss::Error` when either side is not numbers and when either stream was declared without a value.

## Practical Examples

### Example 1

Three ways to measure how two columns move together.

<!-- example: kindle/reference/stream/corr_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "Pearson: " << x.corr(y) << "\n";
  std::cout << "Spearman: " << x.corr(y, pluss::table::ShelfCorrMethod::Spearman) << "\n";
  std::cout << "Kendall: " << x.corr(y, pluss::table::ShelfCorrMethod::KendallTau) << "\n";
  return 0;
}
```

Output

```text
Pearson: 0.855186
Spearman: 0.820783
Kendall: 0.737865
```
<!-- /example -->

### Example 2

A position with a missing value or a NaN on either side is left out.

<!-- example: kindle/reference/stream/corr_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const auto x = Stream(pluss::make_series({1.0, 2.0, nan, 4.0, 5.0}), pluss::make_series({true, true, true, false, true}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0, 4.0, 9.0}));
  std::cout << "corr: " << x.corr(y) << "\n";
  return 0;
}
```

Output

```text
corr: 0.99926
```
<!-- /example -->

### Example 3

The two are paired by position label, so a shorter column pairs with the start of a longer one.

<!-- example: kindle/reference/stream/corr_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  const auto y = Stream(pluss::make_series({2.0, 4.0, 5.0}));
  std::cout << "corr: " << x.corr(y) << "\n";
  return 0;
}
```

Output

```text
corr: 0.981981
```
<!-- /example -->

### Example 4

Fewer than two pairs give NaN.

<!-- example: kindle/reference/stream/corr_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto x = Stream(pluss::make_series({1.0}));
  std::cout << "corr: " << x.corr(x) << "\n";
  return 0;
}
```

Output

```text
corr: nan
```
<!-- /example -->

### Example 5

An error: text has no numbers.

<!-- example: kindle/reference/stream/corr_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"pear", "apple", "fig"}));
  try {
    std::cout << "corr: " << words.corr(words) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "text: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: text: Stream::corr: both operands must be Series
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/corr_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << "corr: " << nothing.corr(nothing) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: corr: Stream::corr: undefined operand. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`corr_with`](corr_with.md): as a value that can be missing
- [`covar`](covar.md): covariance
- [`var`](var.md): spread of one column
- [`std`](std.md): spread of one column

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="compare.html">
    <span class="label">Previous</span>
    <span class="title">compare</span>
  </a>
  <a class="next-link" href="corr_with.html">
    <span class="label">Next</span>
    <span class="title">corr_with</span>
  </a>
</div>
