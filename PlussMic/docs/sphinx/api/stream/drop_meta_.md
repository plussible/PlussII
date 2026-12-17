<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 488794090792 -->

# Stream::drop_meta_

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream& pluss::kindle::Stream::drop_meta_(std::string_view key)
```

## What It Does

Removes an entry from this stream.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry to remove. |

## Returns

A reference to this stream.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Remove one entry.

<!-- example: kindle/reference/stream/drop_meta__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  data.drop_meta_("unit");
  std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

A key that is not there is ignored.

<!-- example: kindle/reference/stream/drop_meta__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  data.drop_meta_("source");
  std::cout << std::boolalpha << data.has_meta("unit") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

The reference returned allows chaining.

<!-- example: kindle/reference/stream/drop_meta__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << data.drop_meta_("unit").size() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/drop_meta__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  auto data = Stream();
  try {
    data.drop_meta_("unit");
  } catch (const pluss::Error& e) {
    std::cout << "drop_meta_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_meta_: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`meta`](meta.md): read entries
- [`with_meta`](with_meta.md): add entries
- [`drop_meta`](drop_meta.md): the other form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="drop_meta.html">
    <span class="label">Previous</span>
    <span class="title">drop_meta</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>
