<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 30f32c7e0620 -->

# Stream::asinh

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::asinh() const
```

## What It Does

Applies the inverse hyperbolic sine, `asinh(x) = ln(x + √(x² + 1))`, to every element. It is defined for every real number and is an odd function, so `asinh(-x)` is `-asinh(x)`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Every finite value has a result; infinity stays infinity with its sign.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no asinh), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Inverse hyperbolic sines of a few values.

<!-- example: kindle/reference/stream/asinh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 1.0, 10.0}));
  out.writeln(data.asinh());
  return 0;
}
```

Output

```text
0  -0.881373587
1  0
2  0.881373587
3  2.99822295
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/asinh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.asinh());
  return 0;
}
```

Output

```text
0  0.881373587
1  1.443635475
2  NULL
3  2.094712547
ptype: Series
```
<!-- /example -->

### Example 3

A negative value mirrors the positive one, and zero is its own result.

<!-- example: kindle/reference/stream/asinh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-5.0, 0.0, 5.0}));
  out.writeln(edge.asinh());
  return 0;
}
```

Output

```text
0  -2.312438341
1  0
2  2.312438341
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/asinh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).asinh());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::asinh is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/asinh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 1.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.asinh());
  return 0;
}
```

Output

```text
 first  -0.881373587
second  0
 third  0.881373587
ptype: Series
```
<!-- /example -->

## See Also

- [`sinh`](sinh.md): the function this one inverts
