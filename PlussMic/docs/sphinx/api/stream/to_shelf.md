<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 64cbac88086b -->

# Stream::to_shelf

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::table::Shelf pluss::kindle::Stream::to_shelf() const
pluss::table::Shelf pluss::kindle::Stream::to_shelf(std::int64_t start, std::int64_t stop) const
```

## What It Does

Gives the values as a `pluss::table::Shelf`, to use the table operations. `tabelize` and `to_shelf()` are the same operation.

## Parameters

| Parameter | Meaning |
|---|---|
| `start` | The first position to take. |
| `stop` | The position to stop before. |

## Returns

A `pluss::table::Shelf`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A column with the same values.

<!-- example: kindle/reference/stream/to_shelf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_shelf().to_string() << "\n";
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

Missing values come across.

<!-- example: kindle/reference/stream/to_shelf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.to_shelf().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
2  4
ptype: Series
```
<!-- /example -->

### Example 3

An all-missing column keeps its kind.

<!-- example: kindle/reference/stream/to_shelf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << data.to_shelf().to_string() << "\n";
  return 0;
}
```

Output

```text
0  NULL
ptype: Note
```
<!-- /example -->

### Example 4

Only a range of positions.

<!-- example: kindle/reference/stream/to_shelf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.to_shelf(1, 3).to_string() << "\n";
  return 0;
}
```

Output

```text
0  1
1  4
ptype: Series
```
<!-- /example -->

### Example 5

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/to_shelf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.to_shelf().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "to_shelf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
to_shelf: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`from_shelf`](from_shelf.md): the reverse
- [`scribbelize`](scribbelize.md): another container

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="to_json.html">
    <span class="label">Previous</span>
    <span class="title">to_json</span>
  </a>
  <a class="next-link" href="to_string.html">
    <span class="label">Next</span>
    <span class="title">to_string</span>
  </a>
</div>
