<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 72136b5109a1 -->

# Stream::isnan

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::isnan() const
```

## What It Does

Marks, at every position, whether the value is NaN (not a number). A missing value is not a NaN and gives false, and so do text, times and durations, which hold no numbers. An infinity is not a NaN either.

## Parameters

None.

## Returns

A new `Stream` of true and false values with the length of the stream. The result has no nulls.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Six positions: a normal number, a NaN, the two infinities, a missing value and another number.

<!-- example: kindle/reference/stream/isnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isnan().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  false
4  false
5  false
ptype: Series
```
<!-- /example -->

### Example 2

Text and times have gaps too, and are judged the same way.

<!-- example: kindle/reference/stream/isnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.isnan().to_string() << "\n";
  std::cout << times.isnan().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
ptype: Series
0  false
1  false
2  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a stream declared without a value has nothing to test.

<!-- example: kindle/reference/stream/isnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.isnan().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnan: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`notnull`](notnull.md): positions that have a value
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`isfinite`](isfinite.md): ordinary numbers only
- [`nnan`](nnan.md): how many are NaN
- [`dropnan`](dropnan.md): remove the NaN positions
- [`fillnan`](fillnan.md): replace the NaN values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isinf.html">
    <span class="label">Previous</span>
    <span class="title">isinf</span>
  </a>
  <a class="next-link" href="isneginf.html">
    <span class="label">Next</span>
    <span class="title">isneginf</span>
  </a>
</div>
