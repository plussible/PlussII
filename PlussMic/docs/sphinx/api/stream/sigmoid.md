<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0fbec00e9aad -->

# Stream::sigmoid

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::sigmoid() const
```

## What It Does

Applies the logistic function, `1 / (1 + e^(−x))`, to every element. It maps every real number into the interval 0 to 1 and is 0.5 at 0. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- Large positive values approach 1 and large negative values approach 0 without overflowing.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no sigmoid), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

The logistic function of a few values.

<!-- example: kindle/reference/stream/sigmoid_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.0, 0.0, 2.0}));
  out.writeln(data.sigmoid());
  return 0;
}
```

Output

```text
0  0.119202922
1  0.5
2  0.880797078
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/sigmoid_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 3, 6, 7}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.sigmoid());
  return 0;
}
```

Output

```text
0  0.5
1  0.9525741268
2  NULL
3  0.9990889488
ptype: Series
```
<!-- /example -->

### Example 3

Far from zero the result saturates at the ends of its range.

<!-- example: kindle/reference/stream/sigmoid_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({-20.0, 0.0, 20.0}));
  out.writeln(edge.sigmoid());
  return 0;
}
```

Output

```text
0  2.061153618e-09
1  0.5
2  0.9999999979
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/sigmoid_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).sigmoid());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::sigmoid is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/sigmoid_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({-2.0, 0.0, 2.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.sigmoid());
  return 0;
}
```

Output

```text
 first  0.119202922
second  0.5
 third  0.880797078
ptype: Series
```
<!-- /example -->

## See Also

- [`logit`](logit.md): the inverse of this function
