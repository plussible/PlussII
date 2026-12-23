<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c6477e5d9df1 -->

# Stream::rank

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::rank(pluss::table::RankTieRule ties = pluss::table::RankTieRule::Average, pluss::table::RankNullRule nulls = pluss::table::RankNullRule::Keep, bool ascending = true, bool percentage = false) const
```

## What It Does

Gives each value its place in sorted order, starting at 1.

## Parameters

| Parameter | Meaning |
|---|---|
| `ties` | What equal values get: `Average` (default) the mean of their places, `Lowest`, `Highest`, `First` in order of appearance, or `Dense` with no gaps between places. From `pluss::table::RankTieRule`. |
| `nulls` | Where missing values go: `Keep` (default) leaves them missing, `Top` ranks them first, `Bottom` last. From `pluss::table::RankNullRule`. |
| `ascending` | True (the default) gives place 1 to the smallest. |
| `percentage` | True divides the places by the number ranked. |

## Returns

A new `Stream` of places with the length of the stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

The default: equal values share the average of their places.

<!-- example: kindle/reference/stream/rank_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1.5
2  4
3  1.5
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Every tie rule.

<!-- example: kindle/reference/stream/rank_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "Average\n" << data.rank(pluss::table::RankTieRule::Average).to_string() << "\n";
  std::cout << "Lowest\n" << data.rank(pluss::table::RankTieRule::Lowest).to_string() << "\n";
  std::cout << "Highest\n" << data.rank(pluss::table::RankTieRule::Highest).to_string() << "\n";
  std::cout << "First\n" << data.rank(pluss::table::RankTieRule::First).to_string() << "\n";
  std::cout << "Dense\n" << data.rank(pluss::table::RankTieRule::Dense).to_string() << "\n";
  return 0;
}
```

Output

```text
Average
0  3
1  1.5
2  4
3  1.5
4  5
ptype: Series
Lowest
0  3
1  1
2  4
3  1
4  5
ptype: Series
Highest
0  3
1  2
2  4
3  2
4  5
ptype: Series
First
0  3
1  1
2  4
3  2
4  5
ptype: Series
Dense
0  2
1  1
2  3
3  1
4  4
ptype: Series
```
<!-- /example -->

### Example 3

What happens to missing values: keep them missing, or rank them first or last.

<!-- example: kindle/reference/stream/rank_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "Keep\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep).to_string() << "\n";
  std::cout << "Top\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Top).to_string() << "\n";
  std::cout << "Bottom\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Bottom).to_string() << "\n";
  return 0;
}
```

Output

```text
Keep
0  2
1  NULL
2  3
3  1
4  NULL
ptype: Series
Top
0  4
1  1.5
2  5
3  3
4  1.5
ptype: Series
Bottom
0  2
1  4.5
2  3
3  1
4  4.5
ptype: Series
```
<!-- /example -->

### Example 4

Descending order, then places as fractions of the count.

<!-- example: kindle/reference/stream/rank_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, false).to_string() << "\n";
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, true, true).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4.5
2  2
3  4.5
4  1
ptype: Series
0  0.6
1  0.3
2  0.8
3  0.3
4  1
ptype: Series
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/rank_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.rank().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rank: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): the values in order
- [`top`](top.md): the largest values
- [`bottom`](bottom.md): the smallest values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rand.html">
    <span class="label">Previous</span>
    <span class="title">rand</span>
  </a>
  <a class="next-link" href="rdiv.html">
    <span class="label">Next</span>
    <span class="title">rdiv</span>
  </a>
</div>
