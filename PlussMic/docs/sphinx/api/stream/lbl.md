<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6873d8d9a7cb -->

# Stream::lbl

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamLabelAccessor pluss::kindle::Stream::lbl() const
```

## What It Does

Opens the label accessor, which reads, replaces and aligns case labels.

## Parameters

None.

## Returns

A `pluss::kindle::StreamLabelAccessor`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Whether there are labels, and what they are.

<!-- example: kindle/reference/stream/lbl_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << std::boolalpha << named.lbl().has() << "\n";
  std::cout << named.lbl().values().to_string() << "\n";
  return 0;
}
```

Output

```text
true
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 2

Replace the labels.

<!-- example: kindle/reference/stream/lbl_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.lbl().set(pluss::table::Shelf(pluss::make_note({"x", "y", "z"}))).to_string() << "\n";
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

Number the positions, or drop the labels.

<!-- example: kindle/reference/stream/lbl_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto named = Stream(pluss::make_series({3.0, 1.0, 4.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << named.lbl().range().to_string() << "\n";
  std::cout << named.lbl().reset().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
2  4
ptype: Series
0  3
1  1
2  4
ptype: Series
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/lbl_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.lbl().has() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "lbl: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
lbl: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`label`](label.md): the labels themselves
- [`with_label`](with_label.md): attach labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="land.html">
    <span class="label">Previous</span>
    <span class="title">land</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>
