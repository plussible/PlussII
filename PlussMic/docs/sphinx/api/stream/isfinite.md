<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a6f4096e58ce -->

# Stream::isfinite

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::isfinite() const
```

## What It Does

Marks, at every position, whether the value is an ordinary number: not NaN, not an infinity and not missing. Use it to find the values that are safe to use in arithmetic. Unlike `isnan` and `isinf`, which answer false for text, `isfinite` is only defined for numbers and raises for text, times and durations.

## Parameters

None.

## Returns

A new `Stream` of true and false values with the length of the stream. A missing value gives false.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations, and when the stream was declared without a value.

## Practical Examples

### Example 1

Only the ordinary numbers are finite: NaN, both infinities and the missing value are not.

<!-- example: kindle/reference/stream/isfinite_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.isfinite().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
4  false
5  true
ptype: Series
```
<!-- /example -->

### Example 2

A stream with only ordinary numbers is finite everywhere.

<!-- example: kindle/reference/stream/isfinite_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.5, -3.0}));
  std::cout << data.isfinite().to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
ptype: Series
```
<!-- /example -->

### Example 3

Combined with a comparison, it keeps only usable numbers. The missing position stays missing, because there is nothing to compare.

<!-- example: kindle/reference/stream/isfinite_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  const auto usable = data.isfinite();
  std::cout << usable.land(data.gt(0.0)).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  false
4  NULL
5  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no numbers to test.

<!-- example: kindle/reference/stream/isfinite_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.isfinite().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "isfinite: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isfinite: Stream::isfinite is only valid for Series payload
```
<!-- /example -->

## See Also

- [`isnull`](isnull.md): missing values
- [`notnull`](notnull.md): positions that have a value
- [`isnan`](isnan.md): values that are not a number
- [`notnan`](notnan.md): values that are not NaN
- [`isinf`](isinf.md): either infinity
- [`notinf`](notinf.md): values that are not infinite
- [`dropinf`](dropinf.md): remove the infinities
- [`fillinvalid`](fillinvalid.md): replace missing, NaN and infinite values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="invalid.html">
    <span class="label">Previous</span>
    <span class="title">invalid</span>
  </a>
  <a class="next-link" href="isinf.html">
    <span class="label">Next</span>
    <span class="title">isinf</span>
  </a>
</div>
