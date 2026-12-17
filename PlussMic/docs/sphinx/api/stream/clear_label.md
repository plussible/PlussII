<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2b6eb0dde782 -->

# Stream::clear_label

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::clear_label() const
```

## What It Does

Gives a copy without case labels.

## Parameters

None.

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Remove the labels.

<!-- example: kindle/reference/stream/clear_label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.clear_label().to_string() << "\n";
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

<!-- example: kindle/reference/stream/clear_label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << std::boolalpha << named.has_label() << " " << named.clear_label().has_label() << "\n";
  return 0;
}
```

Output

```text
true false
```
<!-- /example -->

### Example 3

Without labels there is nothing to do.

<!-- example: kindle/reference/stream/clear_label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  std::cout << std::boolalpha << data.clear_label().has_label() << "\n";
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

<!-- example: kindle/reference/stream/clear_label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream();
  try {
    data.clear_label();
  } catch (const pluss::Error& e) {
    std::cout << "clear_label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
clear_label: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`clear_label_`](clear_label_.md): the in-place form
- [`with_label`](with_label.md): attach labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="catify.html">
    <span class="label">Previous</span>
    <span class="title">catify</span>
  </a>
  <a class="next-link" href="clear_label_.html">
    <span class="label">Next</span>
    <span class="title">clear_label_</span>
  </a>
</div>
