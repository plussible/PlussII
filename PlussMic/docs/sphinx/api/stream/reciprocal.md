<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c02ffc1c5a1c -->

# Stream::reciprocal

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::reciprocal() const
```

## What It Does

Returns `1 / x` for every element. It inverts a column without writing a division. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Zero gives `Inf` (or `-Inf` for a negative zero); it never throws.
- A whole-number column is read as `Float64`, so the reciprocal of `4` is 0.25, not 0.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no reciprocal), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Reciprocals of a few values.

<!-- example: kindle/reference/stream/reciprocal_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.5, 2.0, -4.0, 10.0}));
  out.writeln(data.reciprocal());
  return 0;
}
```

Output

```text
0  2
1  0.5
2  -0.25
3  0.1
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/reciprocal_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{2, 4, 8, 9}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.reciprocal());
  return 0;
}
```

Output

```text
0  0.5
1  0.25
2  NULL
3  0.1111111111
ptype: Series
```
<!-- /example -->

### Example 3

Zero has no reciprocal and gives infinity.

<!-- example: kindle/reference/stream/reciprocal_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, 0.5, -4.0}));
  out.writeln(edge.reciprocal());
  return 0;
}
```

Output

```text
0  inf
1  2
2  -0.25
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/reciprocal_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).reciprocal());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::reciprocal is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/reciprocal_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.5, 2.0, -4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.reciprocal());
  return 0;
}
```

Output

```text
 first  2
second  0.5
 third  -0.25
ptype: Series
```
<!-- /example -->

## See Also

- [`div`](div.md): division by a scalar or another shelf
