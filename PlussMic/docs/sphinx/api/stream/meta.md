<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 439cb26e3555 -->

# Stream::meta

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::optional<std::string> pluss::kindle::Stream::meta(std::string_view key) const
const std::unordered_map<std::string, std::string>& pluss::kindle::Stream::meta() const
```

## What It Does

Reads the notes attached to the stream: with a key, that one entry; without, all of them.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry to read. |

## Returns

With a key, a `std::optional<std::string>` that is empty when there is no such entry. Without, the whole map.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

One entry.

<!-- example: kindle/reference/stream/meta_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << data.meta("unit").value_or("none") << "\n";
  return 0;
}
```

Output

```text
kg
```
<!-- /example -->

### Example 2

A key that is not there.

<!-- example: kindle/reference/stream/meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << data.meta("source").value_or("none") << "\n";
  return 0;
}
```

Output

```text
none
```
<!-- /example -->

### Example 3

Every entry.

<!-- example: kindle/reference/stream/meta_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  for (const auto& [key, value] : data.meta()) std::cout << key << " = " << value << "\n";
  return 0;
}
```

Output

```text
unit = kg
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.meta("unit").value_or("none") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
meta: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`has_meta`](has_meta.md): whether an entry exists
- [`with_meta`](with_meta.md): add entries

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="min.html">
    <span class="label">Next</span>
    <span class="title">min</span>
  </a>
</div>
