<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 484fbcafc8fd -->

# Stream::fillnan

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::fillnan(const pluss::mic::FillValue& value) const
```

## What It Does

Replaces every NaN with a number and returns the result. Missing values and infinities are left as they are, because they are different things: use `fillnull` for the first and `fillinf` for the second, or `fillinvalid` for all of them at once. A NaN is a value, so it is not "missing" in the sense of `isnull`.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The number that replaces each match: any C++ number type, or a series that holds exactly one number. Text, times and durations are refused. |

## Returns

A new `Stream` of the same length. Positions that do not match, including missing ones, are unchanged.

## Errors

Raises `pluss::Error` when `value` is text, a time or a duration, when a series fill does not hold exactly one number, and when the stream was declared without a value.

## Practical Examples

### Example 1

Six positions; only the matching values change, and the missing position stays missing.

<!-- example: kindle/reference/stream/fillnan_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  std::cout << data.fillnan(0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  inf
3  -inf
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 2

A series that holds one number is a fill too, and so is any C++ number type.

<!-- example: kindle/reference/stream/fillnan_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>
#include <limits>

using pluss::kindle::Stream;

int main() {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  const auto data = Stream(pluss::make_series({1.0, nan, inf, -inf, 5.0, 6.0}), pluss::make_series({true, true, true, true, false, true}));
  const float level = 0.5f;
  std::cout << data.fillnan(pluss::make_series(100.0)).to_string() << "\n";
  std::cout << data.fillnan(level).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  100
2  inf
3  -inf
4  NULL
5  6
ptype: Series
0  1
1  0.5
2  inf
3  -inf
4  NULL
5  6
ptype: Series
```
<!-- /example -->

### Example 3

Nothing to replace gives the same values back; text is returned unchanged too.

<!-- example: kindle/reference/stream/fillnan_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  std::cout << data.fillnan(0.0).to_string() << "\n";
  std::cout << words.fillnan(0.0).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
ptype: Series
0  apple
1  NULL
2  fig
3  NULL
ptype: Note
```
<!-- /example -->

### Example 4

An error: the fill must be a number.

<!-- example: kindle/reference/stream/fillnan_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillnan("none").to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnan: Stream::fillnan: this fill needs a number, not text
```
<!-- /example -->

### Example 5

An error: a series fill must hold exactly one number.

<!-- example: kindle/reference/stream/fillnan_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    std::cout << data.fillnan(pluss::make_series({1.0, 2.0})).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnan: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnan: fill value: a Series fill must hold exactly one value (it has 2)
```
<!-- /example -->

## See Also

- [`isnan`](isnan.md): find them first
- [`nnan`](nnan.md): count them
- [`fillnull`](fillnull.md): replace missing values
- [`fillinvalid`](fillinvalid.md): replace missing, NaN and infinite values
- [`dropnan`](dropnan.md): remove NaN positions instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillinvalid.html">
    <span class="label">Previous</span>
    <span class="title">fillinvalid</span>
  </a>
  <a class="next-link" href="fillneginf.html">
    <span class="label">Next</span>
    <span class="title">fillneginf</span>
  </a>
</div>
