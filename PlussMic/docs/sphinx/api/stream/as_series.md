<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 912efca41ceb -->

# Stream::as_series

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
const pluss::Series& pluss::kindle::Stream::as_series() const
```

## What It Does

Gives the values as a `pluss::Series`. Use it when you know the stream holds that kind; `kind` tells you.

## Parameters

None.

## Returns

A `pluss::Series`, by reference: it is the stored column itself, not a copy.

## Errors

Raises `pluss::Error` when the stream holds another kind or was declared without a value.

## Practical Examples

### Example 1

Take the column out to use it with functions that work on it.

<!-- example: kindle/reference/stream/as_series_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[5], strides=[1], dtype=float64, platform=cpu, numel=5, contiguous=true)
data=[3, 1, 4, 1, 5]
```
<!-- /example -->

### Example 2

A selection gives just those values.

<!-- example: kindle/reference/stream/as_series_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(1).as_series() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[1], strides=[1], dtype=float64, platform=cpu, numel=1, contiguous=true)
data=[3]
```
<!-- /example -->

### Example 3

The column that comes back does not say which values are missing, and what sits at a missing position means nothing; use `notnull` for that.

<!-- example: kindle/reference/stream/as_series_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.as_series() << "\n";
  std::cout << data.notnull().to_string() << "\n";
  return 0;
}
```

Output

```text
pluss::Series(shape=[3], strides=[1], dtype=float64, platform=cpu, numel=3, contiguous=true)
data=[3, 1, 4]
0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 4

An error: the values are of another kind.

<!-- example: kindle/reference/stream/as_series_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  try {
    std::cout << data.as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_series: Stream payload is not Series
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/as_series_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.as_series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_series: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): which kind is held
- [`tabelize`](tabelize.md): the values as a column of any kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_note.html">
    <span class="label">Previous</span>
    <span class="title">as_note</span>
  </a>
  <a class="next-link" href="as_timeline.html">
    <span class="label">Next</span>
    <span class="title">as_timeline</span>
  </a>
</div>
