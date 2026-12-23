<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1a67067f632e -->

# Stream::gather

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::gather(const std::vector<std::int64_t>& source, std::int64_t shift = 0, bool trim_trailing = true) const
```

## What It Does

Builds a new stream from the records at the given positions, leaving missing values where there is no record. It is the step that lines one column up with another.

## Parameters

| Parameter | Meaning |
|---|---|
| `source` | The position to read for each row; -1 for none. |
| `shift` | Added to every position. |
| `trim_trailing` | True (default): rows at the end that point past the data are dropped. False: they are kept as missing. |

## Returns

A new `Stream`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Pick the records named by position.

<!-- example: kindle/reference/stream/gather_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.gather({2, 0, 2}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  3
2  4
ptype: Series
```
<!-- /example -->

### Example 2

A position of -1 gives a missing value.

<!-- example: kindle/reference/stream/gather_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.gather({0, -1, 1}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  1
ptype: Series
```
<!-- /example -->

### Example 3

A shift moves every position.

<!-- example: kindle/reference/stream/gather_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.gather({0, 1}, 2).to_string() << "\n";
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

### Example 4

Positions past the end are cut from the tail unless asked for.

<!-- example: kindle/reference/stream/gather_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.gather({0, 9}).to_string() << "\n";
  std::cout << data.gather({0, 9}, 0, false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
ptype: Series
0  3
1  NULL
ptype: Series
```
<!-- /example -->

## See Also

- [`take`](take.md): positions that must exist
- [`reduce_groups`](reduce_groups.md): statistics per group of positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_shelf.html">
    <span class="label">Previous</span>
    <span class="title">from_shelf</span>
  </a>
  <a class="next-link" href="ge.html">
    <span class="label">Next</span>
    <span class="title">ge</span>
  </a>
</div>
