<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7c938ece73c6 -->

# Stream::asin

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::asin() const
```

## What It Does

Applies the inverse sine, in radians, to every element. It is defined for values from −1 to 1. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- A value outside −1 to 1 gives `NaN`; it never throws.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no asin), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

Inverse sines of values from −1 to 1.

<!-- example: kindle/reference/stream/asin_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5, 1.0}));
  out.writeln(data.asin());
  return 0;
}
```

Output

```text
0  -1.570796327
1  0
2  0.5235987756
3  1.570796327
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/asin_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 1, 2}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.asin());
  return 0;
}
```

Output

```text
0  0
1  1.570796327
2  NULL
3  NaN
ptype: Series
```
<!-- /example -->

### Example 3

A value outside the interval has no real result and becomes `NaN`.

<!-- example: kindle/reference/stream/asin_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-2.0, 0.5, 2.0}));
  out.writeln(edge.asin());
  return 0;
}
```

Output

```text
0  NaN
1  0.5235987756
2  NaN
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/asin_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).asin());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::asin is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/asin_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.asin());
  return 0;
}
```

Output

```text
 first  -1.570796327
second  0
 third  0.5235987756
ptype: Series
```
<!-- /example -->

## See Also

- [`sin`](sin.md): the function this one inverts
