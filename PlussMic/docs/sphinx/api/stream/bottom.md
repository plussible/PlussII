<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 06761b0e2394 -->

# Stream::bottom

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::bottom(std::int64_t n) const
```

## What It Does

Gives the `n` smallest values. It is a shorter way to sort and take from the start.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many values to keep. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` for a negative `n` and when the stream was declared without a value.

## Practical Examples

### Example 1

The two smallest values.

<!-- example: kindle/reference/stream/bottom_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.bottom(2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
ptype: Series
```
<!-- /example -->

### Example 2

Asking for more than there are gives what there is; missing values come last.

<!-- example: kindle/reference/stream/bottom_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.bottom(10).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  3
2  4
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Text is ordered as text, and labels come along.

<!-- example: kindle/reference/stream/bottom_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.bottom(2).to_string() << "\n";
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.bottom(1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  apple
1  fig
ptype: Note
tue  1
ptype: Series
```
<!-- /example -->

### Example 4

An error: the count cannot be negative.

<!-- example: kindle/reference/stream/bottom_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.bottom(-1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Stream::bottom: n must be >= 0
```
<!-- /example -->

## See Also

- [`top`](top.md): the other end
- [`sort`](sort.md): all values in order
- [`rank`](rank.md): each value's place

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="bounded.html">
    <span class="label">Next</span>
    <span class="title">bounded</span>
  </a>
</div>
