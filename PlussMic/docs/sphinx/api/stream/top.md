<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a99df0763e4a -->

# Stream::top

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::top(std::int64_t n) const
```

## What It Does

Gives the `n` largest values. It is a shorter way to sort and take from the start.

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

The two largest values.

<!-- example: kindle/reference/stream/top_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.top(2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  5
1  4
ptype: Series
```
<!-- /example -->

### Example 2

Asking for more than there are gives what there is; missing values come last.

<!-- example: kindle/reference/stream/top_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.top(10).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
2  1
3  NULL
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Text is ordered as text, and labels come along.

<!-- example: kindle/reference/stream/top_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.top(2).to_string() << "\n";
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.top(1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  pear
1  kiwi
ptype: Note
wed  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: the count cannot be negative.

<!-- example: kindle/reference/stream/top_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.top(-1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "top: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
top: Stream::top: n must be >= 0
```
<!-- /example -->

## See Also

- [`bottom`](bottom.md): the other end
- [`sort`](sort.md): all values in order
- [`rank`](rank.md): each value's place

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_string.html">
    <span class="label">Previous</span>
    <span class="title">to_string</span>
  </a>
  <a class="next-link" href="transform.html">
    <span class="label">Next</span>
    <span class="title">transform</span>
  </a>
</div>
