<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5dec99da7083 -->

# Stream::exp2

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::exp2() const
```

## What It Does

Returns `2` raised to every element, `2^x`. The exponent may be a fraction or negative. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A result too large for `Float64` is `Inf`, and a very negative exponent gives 0.
- A whole-number column is read as exponents, so `3` gives 8.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no exp2), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Powers of two for whole and fractional exponents.

<!-- example: kindle/reference/stream/exp2_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5, 10.0}));
  out.writeln(data.exp2());
  return 0;
}
```

Output

```text
0  0.5
1  1
2  1.414213562
3  1024
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/exp2_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{3, 10, 20, 21}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.exp2());
  return 0;
}
```

Output

```text
0  8
1  1024
2  NULL
3  2097152
ptype: Series
```
<!-- /example -->

### Example 3

A very large exponent overflows to infinity and a very negative one underflows to zero.

<!-- example: kindle/reference/stream/exp2_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1075.0, -1.0, 1024.0}));
  out.writeln(edge.exp2());
  return 0;
}
```

Output

```text
0  0
1  0.5
2  inf
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/exp2_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).exp2());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::exp2 is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/exp2_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.exp2());
  return 0;
}
```

Output

```text
 first  0.5
second  1
 third  1.414213562
ptype: Series
```
<!-- /example -->

## See Also

- [`exp`](exp.md): e raised to every element
