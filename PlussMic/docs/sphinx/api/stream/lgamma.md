<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e61ed07e6b24 -->

# Stream::lgamma

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::lgamma() const
```

## What It Does

Applies the natural logarithm of the absolute value of the gamma function, `ln|Γ(x)|`, to every element. For a whole number `n` it is `ln((n − 1)!)`, which stays finite for large `n`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Zero and the negative whole numbers give `Inf`, where the gamma function has poles.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no lgamma), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

The log-gamma of a few values; `lgamma(5)` is `ln(24)`.

<!-- example: kindle/reference/stream/lgamma_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.5, 1.0, 2.0, 5.0}));
  out.writeln(data.lgamma());
  return 0;
}
```

Output

```text
0  0.5723649429
1  0
2  0
3  3.17805383
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/lgamma_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 3, 10, 11}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.lgamma());
  return 0;
}
```

Output

```text
0  0
1  0.6931471806
2  NULL
3  15.10441257
ptype: Series
```
<!-- /example -->

### Example 3

The poles of the gamma function give infinity, and a large argument stays finite.

<!-- example: kindle/reference/stream/lgamma_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, -1.0, 0.5, 100.0}));
  out.writeln(edge.lgamma());
  return 0;
}
```

Output

```text
0  inf
1  inf
2  0.5723649429
3  359.1342054
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/lgamma_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).lgamma());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::lgamma is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/lgamma_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.5, 1.0, 2.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.lgamma());
  return 0;
}
```

Output

```text
 first  0.5723649429
second  0
 third  0
ptype: Series
```
<!-- /example -->

## See Also

- [`log`](log.md): the natural logarithm
