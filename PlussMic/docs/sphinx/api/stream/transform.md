<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6dbca48e0401 -->

# Stream::transform

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::transform(const std::function<pluss::kindle::Stream(const pluss::kindle::Stream&)>& fn, pluss::table::ResultShape shape = pluss::table::ResultShape::Preserve) const
```

## What It Does

Applies your function to the whole stream and checks the shape of what comes back.

## Parameters

| Parameter | Meaning |
|---|---|
| `fn` | A function of the whole stream. |
| `shape` | `Preserve` (default), `Reduce`, `Expand` or `Infer`. |

## Returns

A new `Stream`.

## Errors

Raises `pluss::Error` when the function is empty or the result has the wrong shape.

## Practical Examples

### Example 1

Keeps the length by default.

<!-- example: kindle/reference/stream/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto twice = [](const Stream& all) { return all.mul(2.0); };
  std::cout << data.transform(twice).to_string() << "\n";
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

Reduce to one value.

<!-- example: kindle/reference/stream/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.transform([](const Stream& all) { return all.head(1); }, pluss::table::ResultShape::Reduce).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
ptype: Series
```
<!-- /example -->

### Example 3

Let the result decide.

<!-- example: kindle/reference/stream/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.transform([](const Stream& all) { return all.head(2); }, pluss::table::ResultShape::Infer).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
ptype: Series
```
<!-- /example -->

### Example 4

An error: the shape asked for is not the shape returned.

<!-- example: kindle/reference/stream/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.transform([](const Stream& all) { return all.head(2); }).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: Stream::fold: Preserve requires input length
```
<!-- /example -->

## See Also

- [`map`](map.md): same length
- [`flow`](flow.md): no check

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="truediv.html">
    <span class="label">Next</span>
    <span class="title">truediv</span>
  </a>
</div>
