<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9668d583086e -->

# Stream::mode

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::mode(bool drop_nulls = true) const
```

## What It Does

The most frequent value of a stream. When several values occur equally often, the result holds all of them, in order, so it can be longer than one.

## Parameters

| Parameter | Meaning |
|---|---|
| `drop_nulls` | True (the default) ignores missing values. False lets "missing" be one of the candidates. |

## Returns

A new `Stream` with the most frequent value or values. Numbers come back as floating numbers.

## Errors

Raises `pluss::Error` when there is no value to choose from and when the stream was declared without a value.

## Practical Examples

### Example 1

The most frequent value. Values that tie are all returned, in order.

<!-- example: kindle/reference/stream/mode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 3.0}));
  std::cout << data.mode().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
ptype: Series
```
<!-- /example -->

### Example 2

Text, times and durations have a mode too.

<!-- example: kindle/reference/stream/mode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"fig", "pear", "fig"}));
  const auto spans = Stream(pluss::make_duration({"PT1H", "PT2H", "PT2H"}));
  std::cout << words.mode().to_string() << "\n";
  std::cout << spans.mode().to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
ptype: Note
0  PT2H
ptype: Duration
```
<!-- /example -->

### Example 3

With `drop_nulls` false, missing values compete as a value of their own.

<!-- example: kindle/reference/stream/mode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto gaps = Stream(pluss::make_series({1.0, 2.0, 2.0, 0.0, 0.0, 0.0}), pluss::make_series({true, true, true, false, false, false}));
  std::cout << gaps.mode().to_string() << "\n";
  std::cout << gaps.mode(false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
ptype: Series
0  NULL
ptype: Series
```
<!-- /example -->

### Example 4

True and false values give numbers, 1 for true and 0 for false.

<!-- example: kindle/reference/stream/mode_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto flags = Stream(pluss::make_series({true, false, true}));
  std::cout << flags.mode().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
ptype: Series
```
<!-- /example -->

### Example 5

An error: a column of only missing values has no mode.

<!-- example: kindle/reference/stream/mode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto none = Stream(pluss::make_series({3.0, 1.0}), pluss::make_series({false, false}));
  try {
    std::cout << none.mode().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "all missing: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
all missing: Stream::mode: no values
```
<!-- /example -->

### Example 6

An error: a stream declared without a value has nothing to work on.

<!-- example: kindle/reference/stream/mode_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.mode().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mode: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`freq`](freq.md): the count of each value
- [`distinct`](distinct.md): each value once
- [`median`](median.md): the middle value
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mod.html">
    <span class="label">Previous</span>
    <span class="title">mod</span>
  </a>
  <a class="next-link" href="mul.html">
    <span class="label">Next</span>
    <span class="title">mul</span>
  </a>
</div>
