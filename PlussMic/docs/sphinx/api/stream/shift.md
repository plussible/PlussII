<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5f7b5357664c -->

# Stream::shift

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::shift(std::int64_t periods = 1) const
```

## What It Does

Moves every value `periods` positions later (or earlier, when negative) and leaves the vacated positions missing. Use it to compare each value with the one before.

## Parameters

| Parameter | Meaning |
|---|---|
| `periods` | How far to move (default 1). Positive moves values towards the end. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

By default each position takes the value before it.

<!-- example: kindle/reference/stream/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shift().to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  3
2  1
3  4
4  1
ptype: Series
```
<!-- /example -->

### Example 2

A larger step, and a negative one that looks ahead.

<!-- example: kindle/reference/stream/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.shift(2).to_string() << "\n";
  std::cout << data.shift(-1).to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  3
3  1
4  4
ptype: Series
0  1
1  4
2  1
3  5
4  NULL
ptype: Series
```
<!-- /example -->

### Example 3

Zero changes nothing; a step longer than the data leaves only missing values.

<!-- example: kindle/reference/stream/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "pear", "fig", "kiwi"}));
  std::cout << data.shift(0).to_string() << "\n";
  std::cout << data.shift(10).to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  pear
3  fig
4  kiwi
ptype: Note
0  NULL
1  NULL
2  NULL
3  NULL
4  NULL
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.shift().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): fill the vacated positions

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="shuffle.html">
    <span class="label">Next</span>
    <span class="title">shuffle</span>
  </a>
</div>
