<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b4c0bea639c2 -->

# Stream::round

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::round(std::int64_t decimals = 0) const
```

## What It Does

Rounds every value to `decimals` decimal places. A negative `decimals` rounds to tens, hundreds and so on. A value exactly halfway rounds to the even neighbour, so 2.5 becomes 2 and 3.5 becomes 4.

## Parameters

| Parameter | Meaning |
|---|---|
| `decimals` | How many decimal places to keep. `0` (the default) gives whole numbers; a negative number rounds to tens (`-1`), hundreds (`-2`) and so on. |

## Returns

A new `Stream` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations instead of numbers, and when it has no value because it was declared without one.

## Practical Examples

### Example 1

The default rounds to whole numbers.

<!-- example: kindle/reference/stream/round_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1234.5678, 0.4, -0.6}));
  std::cout << data.round().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1235
1  0
2  -1
ptype: Series
```
<!-- /example -->

### Example 2

`decimals` keeps that many decimal places.

<!-- example: kindle/reference/stream/round_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.14159, 2.71828, 1.41421}));
  std::cout << data.round(2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3.14
1  2.72
2  1.41
ptype: Series
```
<!-- /example -->

### Example 3

A negative `decimals` rounds to the left of the decimal point, and a value exactly halfway goes to the even neighbour.

<!-- example: kindle/reference/stream/round_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1234.5678, 2.5, 3.5}));
  std::cout << "to hundreds:\n" << data.round(-2).to_string() << "\nwhole numbers:\n" << data.round().to_string() << "\n";
  return 0;
}
```

Output

```text
to hundreds:
0  1200
1  0
2  0
ptype: Series
whole numbers:
0  1235
1  2
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no numeric value to work on.

<!-- example: kindle/reference/stream/round_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_note({"a", "b"})).round(1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "round: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
round: Stream::round is only valid for Series payload
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`exp`](exp.md): the exponential
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ror.html">
    <span class="label">Previous</span>
    <span class="title">ror</span>
  </a>
  <a class="next-link" href="rpow.html">
    <span class="label">Next</span>
    <span class="title">rpow</span>
  </a>
</div>
