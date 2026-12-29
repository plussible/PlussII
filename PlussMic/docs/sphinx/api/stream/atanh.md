<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6c5df506d811 -->

# Stream::atanh

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::atanh() const
```

## What It Does

Applies the inverse hyperbolic tangent, `atanh(x) = ½ ln((1 + x) / (1 − x))`, to every element. It is defined for `-1 < x < 1`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- `-1` and `1` give `-Inf` and `Inf`; a value outside that range gives `NaN`. It never throws on a value outside the function's domain.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no atanh), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Inverse hyperbolic tangents of values inside the open interval.

<!-- example: kindle/reference/stream/atanh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-0.5, 0.0, 0.5, 0.9}));
  out.writeln(data.atanh());
  return 0;
}
```

Output

```text
0  -0.5493061443
1  0
2  0.5493061443
3  1.47221949
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/atanh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 0, 0, 1}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.atanh());
  return 0;
}
```

Output

```text
0  0
1  0
2  NULL
3  inf
ptype: Series
```
<!-- /example -->

### Example 3

The ends of the interval give infinity and a value beyond them gives `NaN`.

<!-- example: kindle/reference/stream/atanh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1.0, 0.0, 1.0, 2.0}));
  out.writeln(edge.atanh());
  return 0;
}
```

Output

```text
0  -inf
1  0
2  inf
3  NaN
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/atanh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).atanh());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::atanh is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/atanh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-0.5, 0.0, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.atanh());
  return 0;
}
```

Output

```text
 first  -0.5493061443
second  0
 third  0.5493061443
ptype: Series
```
<!-- /example -->

## See Also

- [`tanh`](tanh.md): the function this one inverts
