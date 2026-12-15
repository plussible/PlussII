<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f82c4f40f1ac -->

# Stream::exp

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::exp() const
```

## What It Does

Replaces every value with e raised to that value. It undoes `log`.

## Parameters

None.

## Returns

A new `Stream` of the same length. Each null stays null.

## Errors

Raises `pluss::Error` when the stream holds text, times or durations instead of numbers, and when it has no value because it was declared without one.

## Practical Examples

### Example 1

The exponential of 0 is 1 and of 1 is e.

<!-- example: kindle/reference/stream/exp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 1.0, 2.0}));
  std::cout << data.exp().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  2.718281828
2  7.389056099
ptype: Series
```
<!-- /example -->

### Example 2

`exp` undoes `log`, up to rounding.

<!-- example: kindle/reference/stream/exp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.5, 2.0, 8.0}));
  const auto back = data.log().exp();
  std::cout << back.to_string() << "\n";
  return 0;
}
```

Output

```text
0  0.5
1  2
2  8
ptype: Series
```
<!-- /example -->

### Example 3

An error: text has no numeric value to work on.

<!-- example: kindle/reference/stream/exp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_note({"a", "b"})).exp().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
exp: Stream::exp is only valid for Series payload
```
<!-- /example -->

## See Also

- [`abs`](abs.md): absolute value
- [`clip`](clip.md): limits values to a range
- [`round`](round.md): rounds to a number of decimals
- [`log`](log.md): the natural logarithm

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>
