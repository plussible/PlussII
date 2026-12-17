<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b55ca870779b -->

# Stream::with_label_

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream& pluss::kindle::Stream::with_label_(const pluss::table::Shelf& label)
```

## What It Does

Sets the case labels of this stream.

## Parameters

| Parameter | Meaning |
|---|---|
| `label` | A column with one label for each position. |

## Returns

A reference to this stream.

## Errors

Raises `pluss::Error` when the number of labels differs from the length, and when the stream was declared without a value.

## Practical Examples

### Example 1

Attach labels in place.

<!-- example: kindle/reference/stream/with_label__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  data.with_label_(pluss::table::Shelf(pluss::make_note({"a", "b"})));
  std::cout << data.to_string() << "\n";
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

Replace labels already there.

<!-- example: kindle/reference/stream/with_label__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  named.with_label_(pluss::table::Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << named.to_string() << "\n";
  return 0;
}
```

Output

```text
x  3
y  1
z  4
ptype: Series
```
<!-- /example -->

### Example 3

The reference returned allows chaining.

<!-- example: kindle/reference/stream/with_label__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  std::cout << data.with_label_(pluss::table::Shelf(pluss::make_note({"a", "b"}))).head(1).to_string() << "\n";
  return 0;
}
```

Output

```text
a  1
ptype: Series
```
<!-- /example -->

### Example 4

An error: one label for each position.

<!-- example: kindle/reference/stream/with_label__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0, 2.0}));
  try {
    data.with_label_(pluss::table::Shelf(pluss::make_note({"a"})));
  } catch (const pluss::Error& e) {
    std::cout << "with_label_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with_label_: Stream: label axis length must match payload length
```
<!-- /example -->

## See Also

- [`with_label`](with_label.md): the copying form
- [`clear_label`](clear_label.md): remove labels
- [`label`](label.md): read them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="with_label.html">
    <span class="label">Previous</span>
    <span class="title">with_label</span>
  </a>
  <a class="next-link" href="with_meta.html">
    <span class="label">Next</span>
    <span class="title">with_meta</span>
  </a>
</div>
