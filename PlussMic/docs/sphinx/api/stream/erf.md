<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4b3e4b2ccba4 -->

# Stream::erf

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::erf() const
```

## What It Does

Applies the error function, `erf(x) = 2/√π ∫₀ˣ e^(−t²) dt`, to every element. The result runs from −1 to 1 and is 0 at 0. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Large positive values approach 1 and large negative values approach −1.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no erf), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

The error function of a few values.

<!-- example: kindle/reference/stream/erf_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5, 2.0}));
  out.writeln(data.erf());
  return 0;
}
```

Output

```text
0  -0.8427007929
1  0
2  0.5204998778
3  0.995322265
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/erf_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.erf());
  return 0;
}
```

Output

```text
0  0
1  0.8427007929
2  NULL
3  0.9999779095
ptype: Series
```
<!-- /example -->

### Example 3

The result saturates towards the ends of its range.

<!-- example: kindle/reference/stream/erf_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-3.0, 0.0, 3.0}));
  out.writeln(edge.erf());
  return 0;
}
```

Output

```text
0  -0.9999779095
1  0
2  0.9999779095
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/erf_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).erf());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::erf is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/erf_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.erf());
  return 0;
}
```

Output

```text
 first  -0.8427007929
second  0
 third  0.5204998778
ptype: Series
```
<!-- /example -->

## See Also

- [`erfc`](erfc.md): the complement of this function
