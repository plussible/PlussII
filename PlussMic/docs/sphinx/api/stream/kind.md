<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6fe1eb126b2e -->

# Stream::kind

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
StreamKind pluss::kindle::Stream::kind() const
```

## What It Does

Gives the family of values held: numbers, text, times or durations. Use it to branch before calling a method that only one family supports.

## Parameters

None.

## Returns

A `pluss::kindle::StreamKind`: `Series`, `Note`, `Timeline`, `Duration`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Numbers and text.

<!-- example: kindle/reference/stream/kind_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Series) << "\n";
  const auto words = Stream(pluss::make_note({"a"}));
  std::cout << std::boolalpha << (words.kind() == pluss::kindle::StreamKind::Note) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 2

Times and durations.

<!-- example: kindle/reference/stream/kind_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Timeline) << "\n";
  const auto spans = Stream(pluss::duration::nanos({5}, {1}));
  std::cout << std::boolalpha << (spans.kind() == pluss::kindle::StreamKind::Duration) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 3

A column whose values are all missing keeps its kind.

<!-- example: kindle/reference/stream/kind_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Note) << "\n";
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

<!-- example: kindle/reference/stream/kind_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << (data.kind() == pluss::kindle::StreamKind::Series) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kind: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptype`](ptype.md): the kind as a word
- [`dtype`](dtype.md): the stored number type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>
