<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f63a7bd30364 -->

# Stream::view

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::view(std::int64_t start, std::int64_t stop) const
```

## What It Does

Gives the positions from `start` up to, but not including, `stop`. Negative numbers count from the end. It is the same selection as `slice`.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first position kept. |
| `stop` | The position after the last one kept. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A range in the middle.

<!-- example: kindle/reference/stream/view_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.view(1, 4).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  4
2  1
ptype: Series
```
<!-- /example -->

### Example 2

Negative positions count from the end.

<!-- example: kindle/reference/stream/view_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.view(-3, -1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
ptype: Series
```
<!-- /example -->

### Example 3

A range past the end is cut at the end, and an empty range gives an empty result.

<!-- example: kindle/reference/stream/view_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.view(3, 99).to_string() << "\n";
  std::cout << data.view(2, 2).size() << "\n";
  return 0;
}
```

Output

```text
0  1
1  5
ptype: Series
0
```
<!-- /example -->

### Example 4

Labels are sliced with their values.

<!-- example: kindle/reference/stream/view_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.view(1, 3).to_string() << "\n";
  return 0;
}
```

Output

```text
tue  1
wed  4
ptype: Series
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/view_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.view(0, 1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "view: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
view: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`slice`](slice.md): the same selection
- [`head`](head.md): the first positions
- [`tail`](tail.md): the last positions
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="var.html">
    <span class="label">Previous</span>
    <span class="title">var</span>
  </a>
  <a class="next-link" href="weigh.html">
    <span class="label">Next</span>
    <span class="title">weigh</span>
  </a>
</div>
