<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3d8ccc0761df -->

# Stream::has_meta

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
bool pluss::kindle::Stream::has_meta(std::string_view key) const
```

## What It Does

Whether an entry with this key is attached.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry to look for. |

## Returns

A `bool`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Present and absent keys.

<!-- example: kindle/reference/stream/has_meta_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << std::boolalpha << data.has_meta("unit") << " " << data.has_meta("source") << "\n";
  return 0;
}
```

Output

```text
true false
```
<!-- /example -->

### Example 2

A name is stored as an entry too.

<!-- example: kindle/reference/stream/has_meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).name("price");
  std::cout << std::boolalpha << data.has_meta("name") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Check before reading.

<!-- example: kindle/reference/stream/has_meta_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  if (data.has_meta("unit")) std::cout << *data.meta("unit") << "\n";
  return 0;
}
```

Output

```text
kg
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/has_meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "has_meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has_meta: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`meta`](meta.md): read entries
- [`drop_meta`](drop_meta.md): remove one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="has_label.html">
    <span class="label">Previous</span>
    <span class="title">has_label</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>
