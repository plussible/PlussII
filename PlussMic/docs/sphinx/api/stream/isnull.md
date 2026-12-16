<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 08a0f2043bc6 -->

# Stream::isnull

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::isnull() const
```

## What It Does

Marks, at every position, whether the value is missing (null). Use it to find the gaps before deciding to drop or fill them, or as a filter. A NaN or an infinity is a value, not a missing value, so it is not null here; `isnan`, `isinf` and `isfinite` look for those. Numbers, text, times and durations are all judged the same way.

## Parameters

None.

## Returns

A new `Stream` of true and false values with the length of the stream. The result has no nulls.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Six positions: a normal number, a NaN, the two infinities, a missing value and another number.

<!-- example: kindle/reference/stream/isnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isnull().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  true
5  false
ptype: Series
```
<!-- /example -->

### Example 2

Text and times have gaps too, and are judged the same way.

<!-- example: kindle/reference/stream/isnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.isnull().to_string() << "\n";
  std::cout << times.isnull().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
ptype: Series
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 3

An error: a stream declared without a value has nothing to test.

<!-- example: kindle/reference/stream/isnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.isnull().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnull: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`isfinite`](isfinite.md): ordinary numbers only
- [`nnull`](nnull.md): how many are missing
- [`dropnull`](dropnull.md): remove the missing positions
- [`fillnull`](fillnull.md): fill the missing positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isneginf.html">
    <span class="label">Previous</span>
    <span class="title">isneginf</span>
  </a>
  <a class="next-link" href="isposinf.html">
    <span class="label">Next</span>
    <span class="title">isposinf</span>
  </a>
</div>
