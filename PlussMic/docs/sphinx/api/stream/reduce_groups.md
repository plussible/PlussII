<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2cdf1cb73e7b -->

# Stream::reduce_groups

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::reduce_groups(const std::vector<std::int64_t>& source, std::int64_t shift, const std::vector<std::int64_t>& offsets, GroupReduce op, bool unbiased = true) const
```

## What It Does

Computes one statistic for each group of records. The groups are described by a list of positions and the boundaries between groups.

## Parameters

| Parameter | Meaning |
|---|---|
| `source` | The positions of the records, group after group. |
| `shift` | Added to every position. |
| `offsets` | Where each group starts in `source`, then the total length. |
| `op` | `Count`, `Ndistinct`, `Sum`, `Mean`, `Median`, `Min`, `Max`, `Std` or `Var`. |
| `unbiased` | True (default): divide by one less than the count for `Std` and `Var`. |

## Returns

A new `Stream` with one value per group.

## Errors

Raises `pluss::Error` when the boundaries are inconsistent or the values do not suit the statistic.

## Practical Examples

### Example 1

Sum two groups of records.

<!-- example: kindle/reference/stream/reduce_groups_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 2, 4}, pluss::kindle::GroupReduce::Sum).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  9
ptype: Series
```
<!-- /example -->

### Example 2

Every reduction.

<!-- example: kindle/reference/stream/reduce_groups_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Count).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Ndistinct).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Mean).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Median).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Min).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Max).to_string() << "\n";
  return 0;
}
```

Output

```text
0  4
ptype: Series
0  3
ptype: Series
0  3
ptype: Series
0  2
ptype: Series
0  1
ptype: Series
0  7
ptype: Series
```
<!-- /example -->

### Example 3

Spread, for a sample or a whole population.

<!-- example: kindle/reference/stream/reduce_groups_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Std).to_string() << "\n";
  std::cout << data.reduce_groups({0, 1, 2, 3}, 0, {0, 4}, pluss::kindle::GroupReduce::Var, false).to_string() << "\n";
  return 0;
}
```

Output

```text
0  2.708012802
ptype: Series
0  5.5
ptype: Series
```
<!-- /example -->

### Example 4

An error: the groups must cover the positions exactly.

<!-- example: kindle/reference/stream/reduce_groups_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0, 2.0, 7.0}));
  try {
    std::cout << data.reduce_groups({0, 1}, 0, {0, 1}, pluss::kindle::GroupReduce::Sum).to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "reduce_groups: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reduce_groups: Stream::reduce_groups: offsets must start at 0 and end at source.size()
```
<!-- /example -->

## See Also

- [`group`](group.md): group by key values
- [`gather`](gather.md): pick records

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>
