<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f4a95ae7a53e -->

# Stream::fillnull_

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(double value)
template <std::integral T> pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(T value)
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(const pluss::mic::FillValue& value)
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(std::string_view value)
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(const char* value)
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(const pluss::Timeline& value)
pluss::kindle::Stream& pluss::kindle::Stream::fillnull_(const pluss::Duration& value)
```

## What It Does

The in-place form of `fillnull`: replaces every missing value of this stream with the fill and returns the stream itself, so the call can be chained. Use it when the original is no longer needed. The rules for the kind of the fill are those of `fillnull`; when the fill is refused the stream is left unchanged.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The fill, as for `fillnull`: a number (or a series that holds one number), text, a `pluss::Timeline` or a `pluss::Duration`. |

## Returns

A reference to this `Stream`, now without missing values.

## Errors

Raises `pluss::Error` when `value` is not the kind the stream holds or does not hold exactly one value, and when the stream was declared without a value.

## Practical Examples

### Example 1

The object itself changes: the missing positions now hold the fill.

<!-- example: kindle/reference/stream/fillnull__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  data.fillnull_(0.0);
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  3
ptype: Series
```
<!-- /example -->

### Example 2

The call returns the object, so it chains and can be printed directly.

<!-- example: kindle/reference/stream/fillnull__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << words.fillnull_("none").to_string() << "\n";
  std::cout << words.to_string() << "\n";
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
0  apple
1  none
2  fig
3  none
ptype: Note
```
<!-- /example -->

### Example 3

Times and durations fill the same way.

<!-- example: kindle/reference/stream/fillnull__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT3H"}), pluss::make_series({true, false, true}));
  times.fillnull_(pluss::make_timeline({"2000-01-01"}));
  spans.fillnull_(pluss::make_duration({"PT9H"}));
  std::cout << times.to_string() << "\n";
  std::cout << spans.to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-01-01
1  2000-01-01
2  2025-03-01
ptype: Timeline
0  PT1H
1  PT9H
2  PT3H
ptype: Duration
```
<!-- /example -->

### Example 4

An error: a fill of another kind is refused, and the stream is left as it was.

<!-- example: kindle/reference/stream/fillnull__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    data.fillnull_("none");
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
fillnull_: Stream::fillnull(string) is only valid for Note payload
0  1
1  NULL
2  3
ptype: Series
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): the same fill, as a new stream
- [`fillnan`](fillnan.md): replace NaN values
- [`ffill`](ffill.md): carry the previous value forward

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
