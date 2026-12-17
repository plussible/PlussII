<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 51a88c0e33a3 -->

# Stream::label

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
const std::optional<pluss::table::Shelf>& pluss::kindle::Stream::label() const
```

## What It Does

Gives the case labels, if there are any. Labels name the positions and travel with them through selections and sorting.

## Parameters

None.

## Returns

A `std::optional<pluss::table::Shelf>`: empty when the stream has no labels.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Read the labels.

<!-- example: kindle/reference/stream/label_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  if (const auto& labels = named.label()) std::cout << labels->to_string() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 2

A stream without labels gives nothing.

<!-- example: kindle/reference/stream/label_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.label().has_value() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

Labels follow a selection.

<!-- example: kindle/reference/stream/label_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  const auto last = named.tail(1);
  if (const auto& labels = last.label()) std::cout << labels->to_string() << "\n";
  return 0;
}
```

Output

```text
0  wed
ptype: Note
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/label_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.label().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "label: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
label: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`has_label`](has_label.md): whether there are labels
- [`with_label`](with_label.md): attach labels
- [`lbl`](lbl.md): work with labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kurtosis.html">
    <span class="label">Previous</span>
    <span class="title">kurtosis</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>
