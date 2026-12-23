<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0aeeda91be5f -->

# Stream::bucketize

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::bucketize(pluss::msharp::RangeView::Double bins, pluss::msharp::RangeView::Int labels =
```

## What It Does

Sorts numbers into intervals given by their edges. A value outside every interval is missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `bins` | At least two edges, strictly increasing. |
| `labels` | One number per interval; without them 0, 1, 2 and so on. |
| `right` | True (default): each interval includes its right edge. False: its left edge. |
| `include_lowest` | True: the first interval also includes the first edge. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` for unusable edges or labels, and for values that are not numbers.

## Practical Examples

### Example 1

Which interval each value falls in, numbered from 0.

<!-- example: kindle/reference/stream/bucketize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  0
2  1
3  0
4  2
ptype: Series
```
<!-- /example -->

### Example 2

Choose the numbers given to the intervals.

<!-- example: kindle/reference/stream/bucketize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {10, 20, 30}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  20
1  10
2  20
3  10
4  30
ptype: Series
```
<!-- /example -->

### Example 3

Whether the right edge belongs to an interval, and whether the first edge is included.

<!-- example: kindle/reference/stream/bucketize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({0.0, 2.0}));
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, false).to_string() << "\n";
  std::cout << data.bucketize({0.0, 2.0, 4.0, 6.0}, {}, true, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
ptype: Series
0  0
1  0
ptype: Series
```
<!-- /example -->

### Example 4

An error: the edges must increase.

<!-- example: kindle/reference/stream/bucketize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bucketize({2.0, 1.0}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Stream::bucketize: bin edges must be strictly increasing
```
<!-- /example -->

## See Also

- [`cast`](cast.md): change the kind
- [`select`](select.md): choose by condition

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bounded.html">
    <span class="label">Previous</span>
    <span class="title">bounded</span>
  </a>
  <a class="next-link" href="cast.html">
    <span class="label">Next</span>
    <span class="title">cast</span>
  </a>
</div>
