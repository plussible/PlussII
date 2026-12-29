<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 15c618db2281 -->

# Stream::erfc

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::erfc() const
```

## What It Does

Applies the complementary error function, `erfc(x) = 1 − erf(x)`, to every element. Use it for large `x`, where `1 − erf(x)` would lose its digits to rounding. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- The result runs from 2 down to 0 and is 1 at 0.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no erfc), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

The complementary error function of a few values.

<!-- example: kindle/reference/stream/erfc_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5, 2.0}));
  out.writeln(data.erfc());
  return 0;
}
```

Output

```text
0  1.842700793
1  1
2  0.4795001222
3  0.004677734981
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/erfc_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.erfc());
  return 0;
}
```

Output

```text
0  1
1  0.1572992071
2  NULL
3  2.2090497e-05
ptype: Series
```
<!-- /example -->

### Example 3

For a large value the result keeps small digits that `1 - erf(x)` would round to zero.

<!-- example: kindle/reference/stream/erfc_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-3.0, 0.0, 3.0, 10.0}));
  out.writeln(edge.erfc());
  return 0;
}
```

Output

```text
0  1.99997791
1  1
2  2.2090497e-05
3  2.088487584e-45
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/erfc_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).erfc());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::erfc is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/erfc_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-1.0, 0.0, 0.5}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.erfc());
  return 0;
}
```

Output

```text
 first  1.842700793
second  1
 third  0.4795001222
ptype: Series
```
<!-- /example -->

## See Also

- [`erf`](erf.md): the function this one complements
