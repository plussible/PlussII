<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b6f1eb7e8b38 -->

# Stream::trunc

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::trunc() const
```

## What It Does

Cuts every element to its whole part, towards zero, so `-2.7` becomes `-2` and `2.7` becomes `2`. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A whole number is unchanged.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no trunc), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Fractions cut off towards zero.

<!-- example: kindle/reference/stream/trunc_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.7, -0.5, 0.5, 2.7}));
  out.writeln(data.trunc());
  return 0;
}
```

Output

```text
0  -2
1  -0
2  0
3  2
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/trunc_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.trunc());
  return 0;
}
```

Output

```text
0  1
1  2
2  NULL
3  4
ptype: Series
```
<!-- /example -->

### Example 3

Unlike `floor`, a negative value moves towards zero.

<!-- example: kindle/reference/stream/trunc_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-1.9, 1.9, 4.0}));
  out.writeln(edge.trunc());
  return 0;
}
```

Output

```text
0  -1
1  1
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/trunc_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).trunc());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::trunc is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/trunc_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.7, -0.5, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.trunc());
  return 0;
}
```

Output

```text
 first  -2
second  -0
 third  0
ptype: Series
```
<!-- /example -->

## See Also

- [`frac`](frac.md): the part after the decimal point
