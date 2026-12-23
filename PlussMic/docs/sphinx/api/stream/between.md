<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 71e9271ba42a -->

# Stream::between

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::between(double lo, double hi, bool inclusive = false) const
pluss::kindle::Stream pluss::kindle::Stream::between(double lo, double hi, bool include_left, bool include_right) const
pluss::kindle::Stream pluss::kindle::Stream::between(std::string_view lo, std::string_view hi, bool inclusive = true) const
pluss::kindle::Stream pluss::kindle::Stream::between(std::string_view lo, std::string_view hi, bool include_left, bool include_right) const
pluss::kindle::Stream pluss::kindle::Stream::between(const pluss::kindle::Stream& lo, const pluss::kindle::Stream& hi, bool inclusive = true) const
pluss::kindle::Stream pluss::kindle::Stream::between(const pluss::kindle::Stream& lo, const pluss::kindle::Stream& hi, bool include_left, bool include_right) const
```

## What It Does

Tests, at every position, whether the value lies between a lower and an upper bound. Use it for a range filter such as "dates in 2025" or "readings from 10 to 20". The bounds are numbers, text that reads as times (for a time stream), or streams of the same length, one bound per position. Which ends count as inside differs by overload: the number form excludes both ends unless you pass `true`, while the text and stream forms include both ends unless you pass `false`. When the lower bound is above the upper one the two are swapped, so the order of the bounds does not matter. A position that is null is null in the result.

## Parameters

| Parameter | Meaning |
|---|---|
| `lo` | The lower bound: a number, a time written as text, or a stream. |
| `hi` | The upper bound, of the same type as `lo`. |
| `inclusive` | Whether both ends count as inside. The default is `false` for numbers and `true` for text and for streams. |
| `include_left` | Whether a value equal to the lower bound counts as inside. |
| `include_right` | Whether a value equal to the upper bound counts as inside. |

## Returns

A new `Stream` of true and false values with the length of the stream. A position that is null is null.

## Errors

Raises `pluss::Error` when text bounds are given and the stream is not a time column, when a bound is a stream of a different length, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

Numbers: the default excludes both ends, so a value equal to an end is outside.

<!-- example: kindle/reference/stream/between_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(3.0, 7.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 2

Passing `true` includes both ends.

<!-- example: kindle/reference/stream/between_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(3.0, 7.0, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 3

Each end is chosen on its own: here the lower end is included and the upper end is not.

<!-- example: kindle/reference/stream/between_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(3.0, 7.0, true, false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 4

The ends may be given in either order; the smaller is the lower end.

<!-- example: kindle/reference/stream/between_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 3.0, 5.0, 7.0}));
  std::cout << data.between(7.0, 3.0, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 5

The bounds can be streams too, so every position has its own range. For streams and for text the ends are included by default.

<!-- example: kindle/reference/stream/between_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({4.0, 4.0, 4.0}));
  const auto low = Stream(pluss::make_series({1.0, 4.0, 5.0}));
  const auto high = Stream(pluss::make_series({4.0, 6.0, 9.0}));
  std::cout << data.between(low, high).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 6

A time column takes its bounds as times written as text; the ends are included by default.

<!-- example: kindle/reference/stream/between_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15", "2026-03-01"}));
  std::cout << data.between("2025-01-01", "2025-12-31").to_string() << "\n";
  std::cout << data.between("2025-01-01", "2025-12-31", false, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 7

A null stays null: only the positions with a value are decided.

<!-- example: kindle/reference/stream/between_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}), pluss::make_series({true, false, true, true}));
  std::cout << data.between(2.0, 8.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  NULL
2  false
3  true
ptype: Series
```
<!-- /example -->

### Example 8

An error: text bounds need a time column.

<!-- example: kindle/reference/stream/between_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"apple", "pear", "fig", "pear"}));
  try {
    std::cout << data.between("b", "g").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "between: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
between: Stream::between(string,string,...): requires Timeline payload
```
<!-- /example -->

## See Also

- [`gt`](gt.md): strictly above a value
- [`ge`](ge.md): at or above a value
- [`lt`](lt.md): strictly below a value
- [`le`](le.md): at or below a value
- [`compare`](compare.md): one method for any comparison
- [`land`](land.md): combines two true/false results

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="astype.html">
    <span class="label">Previous</span>
    <span class="title">astype</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>
