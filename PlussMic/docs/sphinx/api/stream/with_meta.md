<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1b3443edeee3 -->

# Stream::with_meta

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::with_meta(std::string key, std::string value) const
pluss::kindle::Stream pluss::kindle::Stream::with_meta(std::initializer_list<std::pair<std::string_view, std::string_view>> items) const
```

## What It Does

Gives a copy with entries of text attached. Use them to record where data came from or what it measures.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry name. |
| `value` | Its text. |
| `items` | Several key and value pairs at once. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

One entry on a copy.

<!-- example: kindle/reference/stream/with_meta_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  const auto tagged = data.with_meta("unit", "kg");
  std::cout << *tagged.meta("unit") << "\n";
  std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  return 0;
}
```

Output

```text
kg
false
```
<!-- /example -->

### Example 2

Several entries at once.

<!-- example: kindle/reference/stream/with_meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  const auto tagged = data.with_meta({{"unit", "kg"}, {"source", "scale"}});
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

<!-- example: kindle/reference/stream/with_meta_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0}));
  const auto tagged = data.with_meta("unit", "kg").with_meta("unit", "g");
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

<!-- example: kindle/reference/stream/with_meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream tagged;
  try {
    tagged.with_meta("unit", "kg");
  } catch (const pluss::Error& e) {
    std::cout << "with_meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
with_meta: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`meta`](meta.md): read entries
- [`drop_meta`](drop_meta.md): remove one
- [`with_meta_`](with_meta_.md): the other form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="with_label_.html">
    <span class="label">Previous</span>
    <span class="title">with_label_</span>
  </a>
  <a class="next-link" href="with_meta_.html">
    <span class="label">Next</span>
    <span class="title">with_meta_</span>
  </a>
</div>
