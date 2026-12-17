<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: adfc335854d0 -->

# Stream::to_string

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::string pluss::kindle::Stream::to_string() const
```

## What It Does

Gives a text form of the stream for printing or logging.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Numbers.

<!-- example: kindle/reference/stream/to_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
3  1
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Text and missing values.

<!-- example: kindle/reference/stream/to_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.to_string() << "\n";
  const auto gaps = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << gaps.to_string() << "\n";
  return 0;
}
```

Output

```text
0  fig
1  apple
2  fig
ptype: Note
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 3

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/to_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_string: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`to_json`](to_json.md): the JSON form
- [`info`](info.md): a short summary

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_shelf.html">
    <span class="label">Previous</span>
    <span class="title">to_shelf</span>
  </a>
  <a class="next-link" href="top.html">
    <span class="label">Next</span>
    <span class="title">top</span>
  </a>
</div>
