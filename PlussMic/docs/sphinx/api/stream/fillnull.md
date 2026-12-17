<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8322e15a5eb7 -->

# Stream::fillnull

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::fillnull(double value) const
template <std::integral T> pluss::kindle::Stream pluss::kindle::Stream::fillnull(T value) const
pluss::kindle::Stream pluss::kindle::Stream::fillnull(const pluss::mic::FillValue& value) const
pluss::kindle::Stream pluss::kindle::Stream::fillnull(std::string_view value) const
pluss::kindle::Stream pluss::kindle::Stream::fillnull(const char* value) const
pluss::kindle::Stream pluss::kindle::Stream::fillnull(const pluss::Timeline& value) const
pluss::kindle::Stream pluss::kindle::Stream::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing (null) value with a fill value and returns the result. Use it when a later step cannot accept gaps. NaN and the infinities are values, so `fillnull` leaves them alone; `fillnan`, `fillinf` or `fillinvalid` handle those. The fill must be the kind the stream holds: a number for numbers, text for text, a `pluss::Timeline` for times and a `pluss::Duration` for durations. A stream keeps the kind it was made with even when every value is missing, so a fill of another kind is refused. `fillnull_` does the same in place.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The fill. A number (any C++ number type, or a series that holds exactly one number), text (a string literal or `std::string_view`), a `pluss::Timeline` or a `pluss::Duration` that holds exactly one value. |

## Returns

A new `Stream` of the same length with every missing position holding `value`.

## Errors

Raises `pluss::Error` when `value` is not the kind the stream holds, when a series, text, time or duration fill holds more or fewer than one value, and when the stream was declared without a value.

## Practical Examples

### Example 1

A number fills the missing positions of a number stream; NaN and infinities are values and stay.

<!-- example: kindle/reference/stream/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillnull(0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  NaN
2  inf
3  -inf
4  0
5  6
ptype: Series
```
<!-- /example -->

### Example 2

Text fills a text stream. A string literal and a `std::string_view` both work.

<!-- example: kindle/reference/stream/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull("none").to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  none
2  fig
3  none
ptype: Note
```
<!-- /example -->

### Example 3

A time fills a time stream.

<!-- example: kindle/reference/stream/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << times.fillnull(pluss::make_timeline({"2000-01-01"})).to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-01-01
1  2000-01-01
2  2025-03-01
ptype: Timeline
```
<!-- /example -->

### Example 4

A duration fills a duration stream.

<!-- example: kindle/reference/stream/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  std::cout << spans.fillnull(pluss::make_duration({"PT9H"})).to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT1H
1  PT9H
2  PT3H
ptype: Duration
```
<!-- /example -->

### Example 5

Any number type works, and so does a series that holds one number; this is the form that takes a general fill value.

<!-- example: kindle/reference/stream/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  const int count = 7;
  std::cout << data.fillnull(count).to_string() << "\n";
  std::cout << data.fillnull(pluss::make_series(0.5)).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  7
2  3
ptype: Series
0  1
1  0.5
2  3
ptype: Series
```
<!-- /example -->

### Example 6

Nothing missing gives the same values back.

<!-- example: kindle/reference/stream/fillnull_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.fillnull(0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 7

An error: the fill must be the kind the stream holds.

<!-- example: kindle/reference/stream/fillnull_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.fillnull("none").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Stream::fillnull(string) is only valid for Note payload
```
<!-- /example -->

### Example 8

An error: a series fill must hold exactly one number.

<!-- example: kindle/reference/stream/fillnull_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.fillnull(pluss::make_series({1.0, 2.0})).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: fill value: a Series fill must hold exactly one value (it has 2)
```
<!-- /example -->

## See Also

- [`fillnull_`](fillnull_.md): the same fill, in place
- [`fillnan`](fillnan.md): replace NaN values
- [`fillinf`](fillinf.md): replace infinities
- [`fillinvalid`](fillinvalid.md): replace missing, NaN and infinite values
- [`ffill`](ffill.md): carry the previous value forward
- [`bfill`](bfill.md): carry the next value backward
- [`interp`](interp.md): interpolate numbers
- [`dropnull`](dropnull.md): remove the missing positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillnull_.html">
    <span class="label">Next</span>
    <span class="title">fillnull_</span>
  </a>
</div>
