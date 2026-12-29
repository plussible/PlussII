<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ff5edf9293bc -->

# Stream::log1p

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::log1p() const
```

## What It Does

Applies `ln(1 + x)` to every element. For a small `x` it keeps digits that `log(1 + x)` would round away. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- `-1` gives `-Inf` and a value below `-1` gives `NaN`.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no log1p), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Logarithms of one plus a few small values.

<!-- example: kindle/reference/stream/log1p_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1e-10, 1.0, 9.0}));
  out.writeln(data.log1p());
  return 0;
}
```

Output

```text
0  0
1  1e-10
2  0.6931471806
3  2.302585093
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/log1p_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.log1p());
  return 0;
}
```

Output

```text
0  0
1  0.6931471806
2  NULL
3  1.386294361
ptype: Series
```
<!-- /example -->

### Example 3

A value of −1 gives negative infinity and a smaller one gives `NaN`.

<!-- example: kindle/reference/stream/log1p_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1.0, -0.5, -2.0}));
  out.writeln(edge.log1p());
  return 0;
}
```

Output

```text
0  -inf
1  -0.6931471806
2  NaN
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/log1p_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).log1p());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::log1p is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/log1p_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1e-10, 1.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.log1p());
  return 0;
}
```

Output

```text
 first  0
second  1e-10
 third  0.6931471806
ptype: Series
```
<!-- /example -->

## See Also

- [`expm1`](expm1.md): the function this one inverts
