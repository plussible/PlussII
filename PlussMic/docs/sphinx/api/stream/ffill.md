<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 43688efb6fa5 -->

# Stream::ffill

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::ffill(std::int64_t limit = -1) const
```

## What It Does

Fills each missing value with the nearest value before it, and returns the result. Use it when the last known value stays true until a new one arrives, such as a price or a status. Positions before the first value have no value to copy and stay missing. The values that are copied are the ones already in the stream, so the kind never changes. NaN and the infinities count as values and are carried like any other value.

## Parameters

| Parameter | Meaning |
|---|---|
| `limit` | How many consecutive missing positions of one gap may be filled, counted from the value that is copied. `-1` (the default) has no limit, `0` fills nothing, and a gap longer than `limit` is filled for its first `limit` positions only. Any other negative value raises. |

## Returns

A new `Stream` of the same length and kind.

## Errors

Raises `pluss::Error` when `limit` is below -1, and when the stream was declared without a value.

## Practical Examples

### Example 1

Each missing position takes the nearest value before it. A gap before the first value has nothing to copy and stays missing.

<!-- example: kindle/reference/stream/ffill_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.ffill().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  1
3  4
4  4
5  6
ptype: Series
```
<!-- /example -->

### Example 2

`limit` caps how many positions of one gap are filled; here at most one.

<!-- example: kindle/reference/stream/ffill_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.ffill(1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  NULL
3  4
4  4
5  6
ptype: Series
```
<!-- /example -->

### Example 3

`limit` of 0 fills nothing.

<!-- example: kindle/reference/stream/ffill_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  std::cout << data.ffill(0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  NULL
3  4
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 4

Text, times and durations carry the same way.

<!-- example: kindle/reference/stream/ffill_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.ffill().to_string() << "\n";
  std::cout << times.ffill().to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  apple
2  fig
3  fig
ptype: Note
0  2025-01-01
1  2025-01-01
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 5

NaN is a value, not a gap: it is carried, never filled.

<!-- example: kindle/reference/stream/ffill_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, 3.0, 4.0}), pluss::make_series({true, true, false, true}));
  std::cout << data.ffill().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  NaN
3  4
ptype: Series
```
<!-- /example -->

### Example 6

An error: `limit` below -1 is not a count.

<!-- example: kindle/reference/stream/ffill_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({true, false, false, true, false, true}));
  try {
    std::cout << data.ffill(-5).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ffill: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ffill: Stream::ffill: limit must be -1 or >= 0
```
<!-- /example -->

## See Also

- [`bfill`](bfill.md): the same, in the other direction
- [`interp`](interp.md): interpolate numbers between neighbours
- [`fillnull`](fillnull.md): fill with one fixed value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="extract.html">
    <span class="label">Previous</span>
    <span class="title">extract</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>
