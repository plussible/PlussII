<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6df6458a60b4 -->

# Stream::lor

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::lor(const pluss::kindle::Stream& other) const
```

## What It Does

Combines two true/false streams with "or": the result is true where at least one is true. Use it to build a filter from several conditions, for example the result of `gt` and the result of `lt`. A position that is null on either side is null in the result. Both sides must hold true/false values.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The stream of true/false values to combine with, of the same length. |

## Returns

A new `Stream` of true and false values with the length of the stream. A position that is null on either side is null.

## Errors

Raises `pluss::Error` when `other` is a stream of a different length, when either side is not a true/false stream, and when a side has no value because it was declared without one.

## Practical Examples

### Example 1

Two conditions combine position by position.

<!-- example: kindle/reference/stream/lor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}));
  const auto b = Stream(pluss::make_series({true, true, false, false}));
  std::cout << a.lor(b).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
ptype: Series
```
<!-- /example -->

### Example 2

The usual use: build a filter from two comparisons.

<!-- example: kindle/reference/stream/lor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 5.0, 9.0, 5.0}));
  const auto above = data.gt(2.0);
  const auto below = data.lt(8.0);
  std::cout << above.lor(below).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 3

A null on either side gives a null; the other positions are decided.

<!-- example: kindle/reference/stream/lor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}), pluss::make_series({true, true, false, true}));
  const auto b = Stream(pluss::make_series({true, true, false, false}));
  std::cout << a.lor(b).to_string() << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  NULL
3  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: the two streams must have the same length.

<!-- example: kindle/reference/stream/lor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto a = Stream(pluss::make_series({true, false, true, false}));
  const auto shorter = Stream(pluss::make_series({true, false}));
  try {
    std::cout << a.lor(shorter).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lor: Stream::lor(Stream): positional logical operation requires identical lengths
```
<!-- /example -->

### Example 5

An error: a stream of numbers is not a true/false stream.

<!-- example: kindle/reference/stream/lor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto flags = Stream(pluss::make_series({true, false, true, false}));
  const auto numbers = Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}));
  try {
    std::cout << flags.lor(numbers).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lor: Stream::lor(Stream): operation requires a Bool Series payload
```
<!-- /example -->

## See Also

- [`land`](land.md): true only where both are true
- [`lxor`](lxor.md): true where exactly one is true
- [`rand`](rand.md): `land` with the operands swapped
- [`ror`](ror.md): `lor` with the operands swapped
- [`rxor`](rxor.md): `lxor` with the operands swapped
- [`gt`](gt.md): a comparison to combine
- [`between`](between.md): a range test to combine

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log.html">
    <span class="label">Previous</span>
    <span class="title">log</span>
  </a>
  <a class="next-link" href="lt.html">
    <span class="label">Next</span>
    <span class="title">lt</span>
  </a>
</div>
