<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4a146f920e2f -->

# Stream::sin

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::sin() const
```

## What It Does

Applies the sine, with the angle in radians, to every element. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- The result runs from −1 to 1.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no sin), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Sines of a few angles in radians.

<!-- example: kindle/reference/stream/sin_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1.5707963267948966, 3.141592653589793}));
  out.writeln(data.sin());
  return 0;
}
```

Output

```text
0  0
1  1
2  1.224646799e-16
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/sin_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.sin());
  return 0;
}
```

Output

```text
0  0
1  0.8414709848
2  NULL
3  0.1411200081
ptype: Series
```
<!-- /example -->

### Example 3

A large angle is reduced by the period, so the result stays between −1 and 1.

<!-- example: kindle/reference/stream/sin_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1.0, 100.0, 1000.0}));
  out.writeln(edge.sin());
  return 0;
}
```

Output

```text
0  -0.8414709848
1  -0.5063656411
2  0.8268795405
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/sin_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).sin());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::sin is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/sin_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1.5707963267948966, 3.141592653589793}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.sin());
  return 0;
}
```

Output

```text
 first  0
second  1
 third  1.224646799e-16
ptype: Series
```
<!-- /example -->

## See Also

- [`cos`](cos.md): the cosine
