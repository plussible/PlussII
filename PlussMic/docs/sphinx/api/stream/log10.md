<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e80ff307b249 -->

# Stream::log10

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::log10() const
```

## What It Does

Applies the base-10 logarithm to every element. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Zero gives `-Inf` and a negative value gives `NaN`; it never throws.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no log10), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Base-10 logarithms of powers of ten.

<!-- example: kindle/reference/stream/log10_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 10.0, 100.0, 0.001}));
  out.writeln(data.log10());
  return 0;
}
```

Output

```text
0  0
1  1
2  2
3  -3
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/log10_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 100, 10000, 10001}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.log10());
  return 0;
}
```

Output

```text
0  0
1  2
2  NULL
3  4.000043427
ptype: Series
```
<!-- /example -->

### Example 3

Zero gives negative infinity and a negative value gives `NaN`.

<!-- example: kindle/reference/stream/log10_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, 1.0, -1.0}));
  out.writeln(edge.log10());
  return 0;
}
```

Output

```text
0  -inf
1  0
2  NaN
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/log10_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).log10());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::log10 is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/log10_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 10.0, 100.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.log10());
  return 0;
}
```

Output

```text
 first  0
second  1
 third  2
ptype: Series
```
<!-- /example -->

## See Also

- [`log2`](log2.md): the base-2 logarithm
