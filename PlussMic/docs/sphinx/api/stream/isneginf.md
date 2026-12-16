<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 26fe0b9ec6d6 -->

# Stream::isneginf

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::isneginf() const
```

## What It Does

Marks, at every position, whether the value is negative infinity. Positive infinity, a NaN, a missing value and every ordinary number give false. `isinf` accepts both infinities.

## Parameters

None.

## Returns

A new `Stream` of true and false values with the length of the stream. The result has no nulls.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Six positions: a normal number, a NaN, the two infinities, a missing value and another number.

<!-- example: kindle/reference/stream/isneginf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isneginf().to_string() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  true
4  false
5  false
ptype: Series
```
<!-- /example -->

### Example 2

Text and times have gaps too, and are judged the same way.

<!-- example: kindle/reference/stream/isneginf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  const auto times = Stream(pluss::make_timeline({"2025-01-01", "2025-02-01", "2025-03-01"}), pluss::make_series({true, false, true}));
  std::cout << words.isneginf().to_string() << "\n";
  std::cout << times.isneginf().to_string() << "\n";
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

<!-- example: kindle/reference/stream/isneginf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream nothing;
  try {
    std::cout << nothing.isneginf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isneginf: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`isposinf`](isposinf.md): only +infinity
- [`nneginf`](nneginf.md): how many are -infinity
- [`dropneginf`](dropneginf.md): remove the -infinity positions
- [`fillneginf`](fillneginf.md): replace the -infinity values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isnan.html">
    <span class="label">Previous</span>
    <span class="title">isnan</span>
  </a>
  <a class="next-link" href="isnull.html">
    <span class="label">Next</span>
    <span class="title">isnull</span>
  </a>
</div>
