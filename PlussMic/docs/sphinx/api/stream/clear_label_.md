<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 964c1ee22ae6 -->

# Stream::clear_label_

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream& pluss::kindle::Stream::clear_label_()
```

## What It Does

Removes the case labels from this stream.

## Parameters

None.

## Returns

A reference to this stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Remove the labels.

<!-- example: kindle/reference/stream/clear_label__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  named.clear_label_();
  std::cout << named.to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
ptype: Series
```
<!-- /example -->

### Example 2

What remains.

<!-- example: kindle/reference/stream/clear_label__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  named.clear_label_();
  std::cout << std::boolalpha << named.has_label() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Without labels there is nothing to do.

<!-- example: kindle/reference/stream/clear_label__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0}));
  data.clear_label_();
  std::cout << std::boolalpha << data.has_label() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/clear_label__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream();
  try {
    data.clear_label_();
  } catch (const pluss::Error& e) {
    std::cout << "clear_label_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clear_label_: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`clear_label`](clear_label.md): the copying form
- [`with_label`](with_label.md): attach labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clear_label.html">
    <span class="label">Previous</span>
    <span class="title">clear_label</span>
  </a>
  <a class="next-link" href="clip.html">
    <span class="label">Next</span>
    <span class="title">clip</span>
  </a>
</div>
