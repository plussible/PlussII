<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5dd1b5969a45 -->

# Stream::logit

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::logit() const
```

## What It Does

Returns the log-odds `ln(p / (1 − p))` of every element. It inverts [`sigmoid`](sigmoid.md): it turns a probability between 0 and 1 into a value on the whole real line. It leaves the stream you call it on alone and returns a new one; there is no in-place form.

- Every present value must be a number; a whole-number stream is read as `Float64`.
- 0 gives `-Inf` and 1 gives `Inf`; a value outside 0 to 1 gives `NaN`.
- A whole-number column is read as `Float64`.
- A null stays null.

## Parameters

None.

## Returns

A new `Stream` of the same length and with the same label. Each present value is replaced by its result; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no logit), and when the stream has no value because it was declared without one.

## Practical Examples

Checklist: floating values (Example 1), whole numbers with a null (Example 2), the edge of the domain (Example 3), a text stream that is refused (Example 4), and the label that carries over (Example 5).

### Example 1

The log-odds of a few probabilities; `0.5` is even odds, so its result is 0.

<!-- example: kindle/reference/stream/logit_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.1, 0.5, 0.9}));
  out.writeln(data.logit());
  return 0;
}
```

Output

```text
0  -2.197224577
1  0
2  2.197224577
ptype: Series
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the null stays null.

<!-- example: kindle/reference/stream/logit_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto counts = Stream(pluss::make_series(std::vector<std::int64_t>{0, 1, 1, 2}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  out.writeln(counts.logit());
  return 0;
}
```

Output

```text
0  -inf
1  inf
2  NULL
3  NaN
ptype: Series
```
<!-- /example -->

### Example 3

The ends of the range give infinity and a value outside it gives `NaN`.

<!-- example: kindle/reference/stream/logit_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto edge = Stream(pluss::make_series({0.0, 0.5, 1.0, 1.5}));
  out.writeln(edge.logit());
  return 0;
}
```

Output

```text
0  -inf
1  0
2  inf
3  NaN
ptype: Series
```
<!-- /example -->

### Example 4

An error: a text stream is refused.

<!-- example: kindle/reference/stream/logit_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(Stream(pluss::make_note({"a", "b"})).logit());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Stream::logit is only valid for Series payload
```
<!-- /example -->

### Example 5

The label of each position carries over to the result.

<!-- example: kindle/reference/stream/logit_5.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using pluss::kindle::Stream;
  pluss::tils::OutputEngine out;
  const auto data = Stream(pluss::make_series({0.1, 0.5, 0.9}), std::nullopt, pluss::table::Shelf(pluss::make_note({"first", "second", "third"})));
  out.writeln(data.logit());
  return 0;
}
```

Output

```text
 first  -2.197224577
second  0
 third  2.197224577
ptype: Series
```
<!-- /example -->

## See Also

- [`sigmoid`](sigmoid.md): the inverse of this function
