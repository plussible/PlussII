<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ab508cf350d3 -->

# Stream::has_label

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
bool pluss::kindle::Stream::has_label() const
```

## What It Does

Whether the stream has case labels.

## Parameters

None.

## Returns

A `bool`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

A plain stream has none.

<!-- example: kindle/reference/stream/has_label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.has_label() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

With labels attached.

<!-- example: kindle/reference/stream/has_label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << std::boolalpha << named.has_label() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Selections keep them.

<!-- example: kindle/reference/stream/has_label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << std::boolalpha << named.head(1).has_label() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/has_label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.has_label() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has_label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has_label: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`label`](label.md): the labels
- [`clear_label`](clear_label.md): remove them

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="has_meta.html">
    <span class="label">Next</span>
    <span class="title">has_meta</span>
  </a>
</div>
