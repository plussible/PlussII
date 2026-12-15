<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8bbb2cf52087 -->

# Stream::log

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::log() const
```

## What It Does

Replaces every value with its natural logarithm. Zero gives negative infinity and a negative value gives NaN; both are values, not nulls.

## Parameters

None.

## Returns

A new `Stream` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations instead of numbers, and when it has no value because it was declared without one.

## Practical Examples

### Example 1

The logarithm of 1 is 0 and of e is 1.

<!-- example: kindle/reference/stream/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.718281828459045, 10.0}));
  std::cout << data.log().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2.302585093
ptype: Series
```
<!-- /example -->

### Example 2

Zero and negative values give infinity and NaN, not an error and not a null.

<!-- example: kindle/reference/stream/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, -1.0, 100.0}));
  const auto out = data.log();
  std::cout << out.to_string() << "\nnulls: " << out.nnull() << ", nan: " << out.nnan() << ", neg inf: " << out.nneginf() << "\n";
  return 0;
}
```

Output

```text
0  -inf
1  NaN
2  4.605170186
ptype: Series
nulls: 0, nan: 1, neg inf: 1
```
<!-- /example -->

### Example 3

An error: text has no numeric value to work on.

<!-- example: kindle/reference/stream/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_note({"a", "b"})).log().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: Stream::log is only valid for Series payload
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`round`](round.md): rounds to a number of decimals
- [`exp`](exp.md): the exponential

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lbl.html">
    <span class="label">Previous</span>
    <span class="title">lbl</span>
  </a>
  <a class="next-link" href="map.html">
    <span class="label">Next</span>
    <span class="title">map</span>
  </a>
</div>
