<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f8b51395a90a -->

# Stream::weigh

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::weigh(pluss::msharp::RangeView::Double weights, pluss::table::WindowStatistic statistic = pluss::table::WindowStatistic::Mean, std::int64_t min_count = 1) const
```

## What It Does

Moves a window of fixed weights along the values.

## Parameters

| Parameter | Meaning |
|---|---|
| `weights` | One weight per position of the window; the last belongs to the current value. |
| `statistic` | What to compute; `Mean` by default. |
| `min_count` | How many values a window needs before it gives a result. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` for empty weights, an impossible `min_count`, or values that are not numbers.

## Practical Examples

### Example 1

A weighted average of each value and the one before.

<!-- example: kindle/reference/stream/weigh_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1.5
2  3.25
3  1.75
4  4
ptype: Series
```
<!-- /example -->

### Example 2

A weighted sum instead.

<!-- example: kindle/reference/stream/weigh_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}, pluss::table::WindowStatistic::Sum).to_string() << "\n";
  return 0;
}
```

Output

```text
0  9
1  6
2  13
3  7
4  16
ptype: Series
```
<!-- /example -->

### Example 3

Ask for fewer values than weights at the start.

<!-- example: kindle/reference/stream/weigh_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.weigh({1.0, 3.0}, pluss::table::WindowStatistic::Mean, 2).to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  1.5
2  3.25
3  1.75
4  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: weights are needed.

<!-- example: kindle/reference/stream/weigh_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.weigh({}).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "weigh: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
weigh: Stream::weigh: weights cannot be empty
```
<!-- /example -->

## See Also

- [`window`](window.md): unweighted windows
- [`bounded`](bounded.md): windows of any shape

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="view.html">
    <span class="label">Previous</span>
    <span class="title">view</span>
  </a>
  <a class="next-link" href="window.html">
    <span class="label">Next</span>
    <span class="title">window</span>
  </a>
</div>
