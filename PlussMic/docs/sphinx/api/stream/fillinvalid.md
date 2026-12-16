<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 187cd3c49035 -->

# Stream::fillinvalid

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::fillinvalid(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces every unusable value with one number: the missing values, NaN and both infinities. Use it as the last step before arithmetic that cannot accept any of them. It is `fillnull`, `fillnan` and `fillinf` in one call with the same fill.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The number that replaces each unusable value: any C++ number type, or a series that holds exactly one number. |

## Returns

A new `Stream` of the same length with no missing, NaN or infinite values.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations (there is no number to fill with), when `value` is not a number, and when the stream was declared without a value.

## Practical Examples

### Example 1

Every kind of unusable value in six positions becomes the fill: NaN, both infinities and the missing value.

<!-- example: kindle/reference/stream/fillinvalid_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillinvalid(0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  0
3  0
4  0
5  6
ptype: Series
```
<!-- /example -->

### Example 2

A series that holds one number is a fill too.

<!-- example: kindle/reference/stream/fillinvalid_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillinvalid(pluss::make_series(-1.0)).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  -1
2  -1
3  -1
4  -1
5  6
ptype: Series
```
<!-- /example -->

### Example 3

Nothing unusable gives the same values back.

<!-- example: kindle/reference/stream/fillinvalid_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.fillinvalid(0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no numbers, so it cannot be repaired with one.

<!-- example: kindle/reference/stream/fillinvalid_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.fillinvalid(0.0).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillinvalid: Stream::fillinvalid is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: the fill must be a number.

<!-- example: kindle/reference/stream/fillinvalid_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillinvalid("none").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillinvalid: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillinvalid: Stream::fillinvalid: this fill needs a number, not text
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): missing values only
- [`fillnan`](fillnan.md): NaN only
- [`fillinf`](fillinf.md): infinities only
- [`isfinite`](isfinite.md): which positions are usable
- [`dropnull`](dropnull.md): remove instead of filling

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillinf.html">
    <span class="label">Previous</span>
    <span class="title">fillinf</span>
  </a>
  <a class="next-link" href="fillnan.html">
    <span class="label">Next</span>
    <span class="title">fillnan</span>
  </a>
</div>
