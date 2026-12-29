<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 496cc66514df -->

# Stream::expm1

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::expm1() const
```

## What It Does

Applies `e^x − 1` to every element. For a small `x` it keeps digits that `exp(x) - 1` would round away. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A very large argument overflows to infinity.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no expm1), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Exponentials minus one for a few small values.

<!-- example: kindle/reference/stream/expm1_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1e-10, 1.0, -1.0}));
  out.writeln(data.expm1());
  return 0;
}
```

Output

```text
0  0
1  1e-10
2  1.718281828
3  -0.6321205588
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/expm1_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.expm1());
  return 0;
}
```

Output

```text
0  0
1  1.718281828
2  NULL
3  19.08553692
ptype: Series
```
<!-- /example -->

### Example 3

A very negative argument approaches −1.

<!-- example: kindle/reference/stream/expm1_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-50.0, 0.0, 800.0}));
  out.writeln(edge.expm1());
  return 0;
}
```

Output

```text
0  -1
1  0
2  inf
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/expm1_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).expm1());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::expm1 is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/expm1_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.0, 1e-10, 1.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.expm1());
  return 0;
}
```

Output

```text
 first  0
second  1e-10
 third  1.718281828
ptype: Series
```
<!-- /example -->

## See Also

- [`log1p`](log1p.md): the function this one inverts
