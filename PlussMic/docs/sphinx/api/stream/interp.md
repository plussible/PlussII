<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 242d13ca7f07 -->

# Stream::interp

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::interp(std::int64_t limit = -1) const
```

## What It Does

Fills each run of missing numbers with values on a straight line between the number before the run and the number after it, and returns the result. Use it for measurements that change smoothly. The line is drawn by position, one step per position, whatever the numbers are. A run at the start or the end of the stream has a number on one side only and stays missing. NaN and the infinities are values and are not filled.

## Parameters

| Parameter | Meaning |
|---|---|
| `limit` | How many consecutive missing positions of one gap may be filled, counted from the start of the gap. `-1` (the default) has no limit and `0` fills nothing. Any other negative value raises. |

## Returns

A new `Stream` of the same length.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations, when `limit` is below -1, and when the stream was declared without a value.

## Practical Examples

### Example 1

The gaps between two numbers are filled on a straight line by position; a gap at the start or the end has no second number to aim at and stays missing.

<!-- example: kindle/reference/stream/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}), pluss::make_series({false, true, false, false, true, false}));
  std::cout << data.interp().to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  2
2  3
3  4
4  5
5  NULL
ptype: Series
```
<!-- /example -->

### Example 2

`limit` caps how many positions of one gap are filled, counted from its start; here two of the three.

<!-- example: kindle/reference/stream/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}), pluss::make_series({true, false, false, false, true}));
  std::cout << data.interp(2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
3  NULL
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Whatever the two numbers are, the gap between them is divided into equal steps.

<!-- example: kindle/reference/stream/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({10.0, 0.0, 0.0, 40.0}), pluss::make_series({true, false, false, true}));
  std::cout << data.interp().to_string() << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  40
ptype: Series
```
<!-- /example -->

### Example 4

Nothing missing gives the same values back.

<!-- example: kindle/reference/stream/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}));
  std::cout << data.interp().to_string() << "\n";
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

### Example 5

An error: only numbers can be interpolated.

<!-- example: kindle/reference/stream/interp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto words = Stream(pluss::make_note({"apple", "pear", "fig", "kiwi"}), pluss::make_series({true, false, true, false}));
  try {
    std::cout << words.interp().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Stream::interp is only valid for numeric Series payload
```
<!-- /example -->

### Example 6

An error: `limit` below -1 is not a count.

<!-- example: kindle/reference/stream/interp_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}));
  try {
    std::cout << data.interp(-5).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Stream::interp: limit must be -1 or >= 0
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): carry the previous value forward
- [`bfill`](bfill.md): carry the next value backward
- [`fillnull`](fillnull.md): fill with one fixed value
- [`dropnull`](dropnull.md): remove the gaps

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info_string.html">
    <span class="label">Previous</span>
    <span class="title">info_string</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>
