<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0193e901a9a3 -->

# Stream::log2

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::log2() const
```

## What It Does

Applies the base-2 logarithm to every element. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Zero gives `-Inf` and a negative value gives `NaN`; it never throws.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no log2), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Base-2 logarithms of powers of two.

<!-- example: kindle/reference/stream/log2_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 8.0, 0.5}));
  out.writeln(data.log2());
  return 0;
}
```

Output

```text
0  0
1  1
2  3
3  -1
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/log2_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{1, 8, 1024, 1025}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.log2());
  return 0;
}
```

Output

```text
0  0
1  3
2  NULL
3  10.00140819
ptype: Series
```
<!-- /example -->

### Example 3

Zero gives negative infinity and a negative value gives `NaN`.

<!-- example: kindle/reference/stream/log2_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, 1.0, -1.0}));
  out.writeln(edge.log2());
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

<!-- example: kindle/reference/stream/log2_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).log2());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::log2 is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/log2_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({1.0, 2.0, 8.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.log2());
  return 0;
}
```

Output

```text
 first  0
second  1
 third  3
ptype: Series
```
<!-- /example -->

## See Also

- [`log10`](log10.md): the base-10 logarithm
