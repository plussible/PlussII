<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 53d7471edfc3 -->

# Stream::mad

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamValue pluss::kindle::Stream::mad() const
```

## What It Does

The median absolute deviation: the median of the distances of every present value from their median. It measures spread like `std`, but one extreme value cannot move it, because a median ignores how far the largest value lies. Missing values are left out first, as in `median`. The result is computed in `Float64`.

## Parameters

None.

## Returns

`StreamValue`, a single value. Read it with `to_dbl()`. The result is a floating number.

## Errors

Raises `pluss::Error` when the stream is not a number column, when it has no present value to work on, and when the stream was declared without a value.

## Practical Examples

Checklist: values with one extreme value (Example 1), whole numbers with a null (Example 2), identical values (Example 3), a text stream that is refused (Example 4).

### Example 1

Four values near each other and one far away: the deviation reflects the four, not the outlier.

<!-- example: kindle/reference/stream/mad_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}));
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

<!-- example: kindle/reference/stream/mad_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 2, 50, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true, true}));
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

<!-- example: kindle/reference/stream/mad_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto same = Stream(pluss::make_series({7.0, 7.0, 7.0}));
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

An error: a text stream is refused.

<!-- example: kindle/reference/stream/mad_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).mad().to_dbl());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::mad is only valid for Series payload
```
<!-- /example -->

## See Also

- [`median`](median.md): the middle value this one measures from.
- [`std`](std.md): the spread that extreme values do move.
