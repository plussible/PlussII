<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ba565ad6886f -->

# Stream::shuffle

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::shuffle(std::optional<std::uint64_t> random_state = std::nullopt) const
```

## What It Does

Gives all the values in random order.

## Parameters

| Parameter | Meaning |
|---|---|
| `random_state` | The seed. Leave it out for a different order each run. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A seed makes the order repeat.

<!-- example: kindle/reference/stream/shuffle_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shuffle(5).to_string() << "\n";
  std::cout << data.shuffle(5).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  5
3  1
4  4
ptype: Series
0  3
1  1
2  5
3  1
4  4
ptype: Series
```
<!-- /example -->

### Example 2

Without a seed the order differs, but the values are the same.

<!-- example: kindle/reference/stream/shuffle_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shuffle().sort().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  3
3  4
4  5
ptype: Series
```
<!-- /example -->

### Example 3

Labels move with their values.

<!-- example: kindle/reference/stream/shuffle_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.shuffle(2).to_string() << "\n";
  return 0;
}
```

Output

```text
mon  3
wed  4
tue  1
ptype: Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/shuffle_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.shuffle(1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shuffle: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shuffle: Stream::shuffle: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sample`](sample.md): a random part
- [`sort`](sort.md): put the values back in order

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shift.html">
    <span class="label">Previous</span>
    <span class="title">shift</span>
  </a>
  <a class="next-link" href="size.html">
    <span class="label">Next</span>
    <span class="title">size</span>
  </a>
</div>
