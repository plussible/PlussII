<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2cdd4356908e -->

# Stream::map

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::map(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn) const
pluss::kindle::Stream pluss::kindle::Stream::map(const std::function<pluss::kindle::StreamValue(const pluss::kindle::StreamValue&)>& fn) const
```

## What It Does

Applies your function and requires a result of the same length.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole stream or of one value. |

## Returns

A new `Stream`.

## Errors

Raises `pluss::Error` when the function is empty, returns nothing, or changes the length.

## Practical Examples

### Example 1

A function of the whole stream.

<!-- example: kindle/reference/stream/map_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Stream& all) { return all.mul(2.0); };
  std::cout << data.map(twice).to_string() << "\n";
  return 0;
}
```

Output

```text
0  6
1  2
2  8
3  2
4  10
ptype: Series
```
<!-- /example -->

### Example 2

A function of each value.

<!-- example: kindle/reference/stream/map_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const pluss::kindle::StreamValue& value) {
    return pluss::kindle::StreamValue(Stream(value.as_series() * 2.0));
  };
  std::cout << data.map(twice).to_string() << "\n";
  return 0;
}
```

Output

```text
0  6
1  2
2  8
3  2
4  10
ptype: Series
```
<!-- /example -->

### Example 3

Text.

<!-- example: kindle/reference/stream/map_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.map([](const Stream& all) { return all.nt().upper(); }).to_string() << "\n";
  return 0;
}
```

Output

```text
0  FIG
1  APPLE
2  FIG
ptype: Note
```
<!-- /example -->

### Example 4

An error: the length must stay the same.

<!-- example: kindle/reference/stream/map_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.map([](const Stream& all) { return all.head(1); }).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "map: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
map: Stream::map: output stream length must match input stream length
```
<!-- /example -->

## See Also

- [`flow`](flow.md): any length
- [`transform`](transform.md): choose the shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lxor.html">
    <span class="label">Previous</span>
    <span class="title">lxor</span>
  </a>
  <a class="next-link" href="matmul.html">
    <span class="label">Next</span>
    <span class="title">matmul</span>
  </a>
</div>
