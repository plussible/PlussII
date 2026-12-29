<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 65006a10af88 -->

# Stream::acosh

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::acosh() const
```

## What It Does

Applies the inverse hyperbolic cosine, `acosh(x) = ln(x + √(x² − 1))`, to every element. It is defined for `x ≥ 1`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A value below 1 gives `NaN`; exactly 1 gives 0. It never throws on a value outside the function's domain.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no acosh), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Inverse hyperbolic cosines of values from 1 upwards.

<!-- example: kindle/reference/stream/acosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 10.0}));
  out.writeln(data.acosh());
  return 0;
}
```

Output

```text
0  0
1  1.316957897
2  2.993222846
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/acosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.acosh());
  return 0;
}
```

Output

```text
0  0
1  2.29243167
2  NULL
3  2.993222846
ptype: Series
```
<!-- /example -->

### Example 3

A value below 1 has no real result and becomes `NaN`; 1 gives 0.

<!-- example: kindle/reference/stream/acosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.5, 1.0, 10.0}));
  out.writeln(edge.acosh());
  return 0;
}
```

Output

```text
0  NaN
1  0
2  2.993222846
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/acosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).acosh());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::acosh is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/acosh_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 10.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.acosh());
  return 0;
}
```

Output

```text
 first  0
second  1.316957897
 third  2.993222846
ptype: Series
```
<!-- /example -->

## See Also

- [`cosh`](cosh.md): the function this one inverts
