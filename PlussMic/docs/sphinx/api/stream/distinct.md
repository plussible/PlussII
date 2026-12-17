<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5bc4cd883948 -->

# Stream::distinct

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::distinct(pluss::kindle::DistinctOptions options = {}) const
```

## What It Does

Gives each different value once. Use `freq` when you also want the counts, and `ndistinct` for the number alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::kindle::DistinctOptions`, listed below. |

## Options

| Field | Type | Default | Effect |
|---|---|---|---|
| `dropnull` | `bool` | `true` | False keeps one entry for the missing values. |

## Returns

A new `Stream` with one position for each different value.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

The first appearance of each value, in order of appearance.

<!-- example: kindle/reference/stream/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.distinct().to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  pear
3  kiwi
ptype: Note
```
<!-- /example -->

### Example 2

Missing values are dropped by default; `dropnull = false` keeps one.

<!-- example: kindle/reference/stream/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << data.distinct().to_string() << "\n";
  pluss::kindle::DistinctOptions options;
  options.dropnull = false;
  std::cout << data.distinct(options).to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  4
2  1
ptype: Series
0  3
1  NULL
2  4
3  1
ptype: Series
```
<!-- /example -->

### Example 3

The number of different values is the size of the result, or `ndistinct`.

<!-- example: kindle/reference/stream/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.distinct().size() << "\n";
  std::cout << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
4
4
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/distinct_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.distinct().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ndistinct`](ndistinct.md): how many different values
- [`freq`](freq.md): values with their counts
- [`duplicated`](duplicated.md): which positions repeat

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="div.html">
    <span class="label">Next</span>
    <span class="title">div</span>
  </a>
</div>
