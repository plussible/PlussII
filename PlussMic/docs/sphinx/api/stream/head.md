<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8c660d74cd56 -->

# Stream::head

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::head(std::int64_t n = 5) const
```

## What It Does

Gives the first `n` positions, in their original order. Use it to look at one end of a long stream; use `slice` for a range in the middle.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many positions to keep (default 5). A value larger than the length keeps everything, and a negative value keeps nothing. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Without an argument, up to five positions.

<!-- example: kindle/reference/stream/head_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(0, 8, pluss::ScalarType::Int64));
  std::cout << data.head().to_string() << "\n";
  return 0;
}
```

Output

```text
0  0
1  1
2  2
3  3
4  4
ptype: Series
```
<!-- /example -->

### Example 2

A chosen number, and a number larger than the length.

<!-- example: kindle/reference/stream/head_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(2).to_string() << "\n";
  std::cout << data.head(99).size() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
ptype: Series
5
```
<!-- /example -->

### Example 3

Missing values and case labels come along.

<!-- example: kindle/reference/stream/head_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.head(2).to_string() << "\n";
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.head(2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
ptype: Series
mon  3
tue  1
ptype: Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/head_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.head().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "head: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
head: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tail`](tail.md): the last positions
- [`slice`](slice.md): a range of positions
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has_meta.html">
    <span class="label">Previous</span>
    <span class="title">has_meta</span>
  </a>
  <a class="next-link" href="info.html">
    <span class="label">Next</span>
    <span class="title">info</span>
  </a>
</div>
