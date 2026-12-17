<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b95c6599fc9e -->

# Stream::with_meta_

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream& pluss::kindle::Stream::with_meta_(std::string key, std::string value)
pluss::kindle::Stream& pluss::kindle::Stream::with_meta_(std::initializer_list<std::pair<std::string_view, std::string_view>> items)
```

## What It Does

Attaches entries of text to this stream. Use them to record where data came from or what it measures.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry name. |
| `value` | Its text. |
| `items` | Several key and value pairs at once. |

## Returns

A reference to this stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

One entry, in place.

<!-- example: kindle/reference/stream/with_meta__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto tagged = Stream(pluss::make_series({1.0}));
  tagged.with_meta_("unit", "kg");
  std::cout << *tagged.meta("unit") << "\n";
  return 0;
}
```

Output

```text
kg
```
<!-- /example -->

### Example 2

Several entries at once.

<!-- example: kindle/reference/stream/with_meta__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto tagged = Stream(pluss::make_series({1.0}));
  tagged.with_meta_({{"unit", "kg"}, {"source", "scale"}});
  std::cout << *tagged.meta("source") << "\n";
  return 0;
}
```

Output

```text
scale
```
<!-- /example -->

### Example 3

Writing a key again replaces its value.

<!-- example: kindle/reference/stream/with_meta__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto tagged = Stream(pluss::make_series({1.0}));
  tagged.with_meta_("unit", "kg").with_meta_("unit", "g");
  std::cout << *tagged.meta("unit") << "\n";
  return 0;
}
```

Output

```text
g
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot take entries.

<!-- example: kindle/reference/stream/with_meta__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  Stream tagged;
  try {
    tagged.with_meta_("unit", "kg");
  } catch (const pluss::Error& e) {
    std::cout << "with_meta_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with_meta_: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`meta`](meta.md): read entries
- [`drop_meta_`](drop_meta_.md): remove one
- [`with_meta`](with_meta.md): the other form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="with_meta.html">
    <span class="label">Previous</span>
    <span class="title">with_meta</span>
  </a>
</div>
