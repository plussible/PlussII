<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f7ad76d56019 -->

# Stream::describe

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::describe(bool render = false) const
```

## What It Does

Summarises the values with a few statistics, each labelled by its name.

## Parameters

| Parameter | Meaning |
|---|---|
| `render` | True also prints the summary; false by default. |

## Returns

A `Stream` of statistics.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Count, mean and spread of numbers.

<!-- example: kindle/reference/stream/describe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.describe().to_string() << "\n";
  return 0;
}
```

Output

```text
count  5
 mean  2.8
  std  1.788854382
  min  1
  25%  1
  50%  3
  75%  4
  max  5
Name: value, ptype: Series
```
<!-- /example -->

### Example 2

Missing values are left out.

<!-- example: kindle/reference/stream/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.describe().to_string() << "\n";
  return 0;
}
```

Output

```text
count  2
 mean  3.5
  std  0.7071067812
  min  3
  25%  3.25
  50%  3.5
  75%  3.75
  max  4
Name: value, ptype: Series
```
<!-- /example -->

### Example 3

Text gets a different summary.

<!-- example: kindle/reference/stream/describe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.describe().to_string() << "\n";
  return 0;
}
```

Output

```text
 count  3
unique  2
   top  fig
  freq  2
Name: value, ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.describe().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`info`](info.md): size and type
- [`mean`](mean.md): one statistic

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="distinct.html">
    <span class="label">Next</span>
    <span class="title">distinct</span>
  </a>
</div>
