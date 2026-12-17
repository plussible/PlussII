<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 91858e679a33 -->

# Stream::with_label

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::with_label(const pluss::table::Shelf& label) const
```

## What It Does

Gives a copy with these case labels.

## Parameters

| Parameter | Meaning |
|---|---|
| `label` | A column with one label for each position. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the number of labels differs from the length, and when the stream was declared without a value.

## Practical Examples

### Example 1

Attach labels to a copy.

<!-- example: kindle/reference/stream/with_label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label(pluss::table::Shelf(pluss::make_note({"a", "b"}))).to_string() << "\n";
  return 0;
}
```

Output

```text
a  1
b  2
ptype: Series
```
<!-- /example -->

### Example 2

The original is unchanged.

<!-- example: kindle/reference/stream/with_label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto named = data.with_label(pluss::table::Shelf(pluss::make_note({"a", "b", "c", "d", "e"})));
  std::cout << std::boolalpha << data.has_label() << " " << named.has_label() << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 3

Numbers can be labels.

<!-- example: kindle/reference/stream/with_label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label(pluss::table::Shelf(pluss::series::arange(100, 102, pluss::ScalarType::Int64))).to_string() << "\n";
  return 0;
}
```

Output

```text
100  1
101  2
ptype: Series
```
<!-- /example -->

### Example 4

An error: one label for each position.

<!-- example: kindle/reference/stream/with_label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    data.with_label(pluss::table::Shelf(pluss::make_note({"a"})));
  } catch (const pluss::Error& e) {
    std::cout << "with_label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with_label: Stream: label axis length must match payload length
```
<!-- /example -->

## See Also

- [`with_label_`](with_label_.md): the in-place form
- [`clear_label`](clear_label.md): remove labels
- [`label`](label.md): read them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="window.html">
    <span class="label">Previous</span>
    <span class="title">window</span>
  </a>
  <a class="next-link" href="with_label_.html">
    <span class="label">Next</span>
    <span class="title">with_label_</span>
  </a>
</div>
