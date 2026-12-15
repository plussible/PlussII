<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 57d79bb70393 -->

# Stream::abs

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::abs() const
```

## What It Does

Replaces every value with its absolute value. Use it when only the size of a number matters, for example the distance of a reading from zero. Nulls stay null, and the length does not change. `abs` leaves the stream you call it on alone and returns a new one; there is no in-place form.

## Parameters

None.

## Returns

A new `Stream` of the same length. Each present value is replaced by its magnitude; each null stays null.

## Errors

Raises `pluss::Error` when the stream is not a number column (a text, time or duration column has no absolute value) and when the stream has no value because it was declared without one.

## Practical Examples

### Example 1

Negative values become positive and zero stays zero.

<!-- example: kindle/reference/stream/abs_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-2.5, 0.0, 3.0, -4.0}));
  std::cout << data.abs().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2.5
1  0
2  3
3  4
ptype: Series
```
<!-- /example -->

### Example 2

A null stays null: only the cells that hold a value change.

<!-- example: kindle/reference/stream/abs_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-2.0, -7.0, 5.0}), pluss::make_series({true, false, true}));
  std::cout << data.abs().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2
1  NULL
2  5
ptype: Series
```
<!-- /example -->

### Example 3

The original is not touched.

<!-- example: kindle/reference/stream/abs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({-1.0, 2.0}));
  const auto magnitudes = data.abs();
  std::cout << "original:\n" << data.to_string() << "\nabs:\n" << magnitudes.to_string() << "\n";
  return 0;
}
```

Output

```text
original:
0  -1
1  2
ptype: Series
abs:
0  1
1  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: text has no absolute value.

<!-- example: kindle/reference/stream/abs_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  try {
    std::cout << Stream(pluss::make_note({"a", "b"})).abs().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
abs: Stream::abs is only valid for Series payload
```
<!-- /example -->

## See Also

- [`clip`](clip.md): limits values to a range instead of changing their sign
- [`round`](round.md): rounds values to a number of decimals
- [`sub`](sub.md): subtraction, which gives signed differences

<div class="pluss-inline-prev-next">
  <a class="next-link" href="add.html">
    <span class="label">Next</span>
    <span class="title">add</span>
  </a>
</div>
