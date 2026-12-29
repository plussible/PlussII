<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 28f99a2a4545 -->

# Stream::cbrt

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::cbrt() const
```

## What It Does

Applies the cube root to every element. Unlike a power with the exponent `1/3`, it accepts a negative number and keeps its sign, so the cube root of `-8` is `-2`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Zero gives 0; a `NaN` input gives `NaN`.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no cbrt), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Cube roots of perfect cubes.

<!-- example: kindle/reference/stream/cbrt_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}));
  out.writeln(data.cbrt());
  return 0;
}
```

Output

```text
0  -3
1  -2
2  0
3  2
4  3
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/cbrt_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 8, 64, 65}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.cbrt());
  return 0;
}
```

Output

```text
0  1
1  2
2  NULL
3  4.020725759
ptype: Series
```
<!-- /example -->

### Example 3

A negative number has a real cube root, and the result is not a whole number when the input is not a cube.

<!-- example: kindle/reference/stream/cbrt_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-10.0, 0.0, 2.0}));
  out.writeln(edge.cbrt());
  return 0;
}
```

Output

```text
0  -2.15443469
1  0
2  1.25992105
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/cbrt_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).cbrt());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::cbrt is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/cbrt_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-27.0, -8.0, 0.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.cbrt());
  return 0;
}
```

Output

```text
 first  -3
second  -2
 third  0
ptype: Series
```
<!-- /example -->

## See Also

- [`pow`](pow.md): a power with any exponent
