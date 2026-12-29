<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 85d9db41a8e6 -->

# Stream::frac

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::frac() const
```

## What It Does

Returns the part of every element after the decimal point, `x − trunc(x)`. The result has the sign of the input, so the fractional part of `-2.5` is `-0.5`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A whole number gives 0.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no frac), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Fractional parts of positive and negative numbers.

<!-- example: kindle/reference/stream/frac_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.5, 2.25, 3.0, 0.75}));
  out.writeln(data.frac());
  return 0;
}
```

Output

```text
0  -0.5
1  0.25
2  0
3  0.75
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/frac_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 7, 12, 13}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.frac());
  return 0;
}
```

Output

```text
0  0
1  0
2  NULL
3  0
ptype: Series
```
<!-- /example -->

### Example 3

A negative number keeps its sign, and a whole number leaves nothing.

<!-- example: kindle/reference/stream/frac_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-0.5, -2.5, 4.0}));
  out.writeln(edge.frac());
  return 0;
}
```

Output

```text
0  -0.5
1  -0.5
2  0
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/frac_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).frac());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::frac is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/frac_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.5, 2.25, 3.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.frac());
  return 0;
}
```

Output

```text
 first  -0.5
second  0.25
 third  0
ptype: Series
```
<!-- /example -->

## See Also

- [`trunc`](trunc.md): the part before the decimal point
