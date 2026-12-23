<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 084f26b2305d -->

# Stream::sample

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::sample(std::int64_t n) const
pluss::kindle::Stream pluss::kindle::Stream::sample(std::int64_t n, std::uint64_t random_state, bool replace = false) const
template <std::floating_point Float> pluss::kindle::Stream pluss::kindle::Stream::sample(Float frac) const
template <std::floating_point Float> pluss::kindle::Stream pluss::kindle::Stream::sample(Float frac, std::uint64_t random_state, bool replace = false) const
```

## What It Does

Draws positions at random. Pass a count or a fraction, and a seed when the result must repeat.

## Parameters

| Parameter | Meaning |
|---|---|
| `n` | How many positions to draw. |
| `frac` | The share of the length to draw, such as `0.5`. |
| `random_state` | The seed. The same seed gives the same draw. |
| `replace` | True lets a position be drawn more than once (default false). |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when more positions are asked for than exist without replacement, and when the stream was declared without a value.

## Practical Examples

### Example 1

Positions chosen at random; the same seed gives the same choice.

<!-- example: kindle/reference/stream/sample_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(3, 7).to_string() << "\n";
  std::cout << data.sample(3, 7).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
1  1
2  5
ptype: Series
0  4
1  1
2  5
ptype: Series
```
<!-- /example -->

### Example 2

With replacement a position can be chosen twice, so the sample may be longer than the data.

<!-- example: kindle/reference/stream/sample_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(7, 11, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  3
3  3
4  4
5  1
6  1
ptype: Series
```
<!-- /example -->

### Example 3

A fraction of the length, with and without replacement.

<!-- example: kindle/reference/stream/sample_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(0.6, 3).to_string() << "\n";
  std::cout << data.sample(1.0, 3, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  5
2  3
ptype: Series
0  1
1  1
2  5
3  3
4  4
ptype: Series
```
<!-- /example -->

### Example 4

Without a seed the choice differs from run to run; its size does not.

<!-- example: kindle/reference/stream/sample_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.sample(2).size() << " " << data.sample(0.4).size() << "\n";
  return 0;
}
```

Output

```text
2 2
```
<!-- /example -->

### Example 5

An error: without replacement you cannot take more than there is.

<!-- example: kindle/reference/stream/sample_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.sample(9, 1).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sample: " << e.message() << "\n";
  }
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
```
<!-- /example -->

## See Also

- [`shuffle`](shuffle.md): all positions in random order
- [`head`](head.md): the first positions
- [`take`](take.md): chosen positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rxor.html">
    <span class="label">Previous</span>
    <span class="title">rxor</span>
  </a>
  <a class="next-link" href="scan.html">
    <span class="label">Next</span>
    <span class="title">scan</span>
  </a>
</div>
