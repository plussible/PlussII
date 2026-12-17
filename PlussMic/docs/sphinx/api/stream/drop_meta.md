<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fcf1cc7f27b8 -->

# Stream::drop_meta

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Stream::drop_meta(std::string_view key) const
```

## What It Does

Gives a copy without one entry.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The entry to remove. |

## Returns

A new `Stream`. The original is unchanged.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Remove one entry.

<!-- example: kindle/reference/stream/drop_meta_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  const auto bare = data.drop_meta("unit");
  std::cout << std::boolalpha << bare.has_meta("unit") << "\n";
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

<!-- example: kindle/reference/stream/drop_meta_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  std::cout << std::boolalpha << data.drop_meta("source").has_meta("unit") << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

The original keeps the entry.

<!-- example: kindle/reference/stream/drop_meta_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({1.0})).with_meta("unit", "kg");
  const auto bare = data.drop_meta("unit");
  std::cout << std::boolalpha << data.has_meta("unit") << " " << bare.has_meta("unit") << "\n";
  return 0;
}
```

Output

```text
true false
```
<!-- /example -->

### Example 4

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/drop_meta_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream();
  try {
    data.drop_meta("unit");
  } catch (const pluss::Error& e) {
    std::cout << "drop_meta: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_meta: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`meta`](meta.md): read entries
- [`with_meta`](with_meta.md): add entries
- [`drop_meta_`](drop_meta_.md): the other form

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="drop_meta_.html">
    <span class="label">Next</span>
    <span class="title">drop_meta_</span>
  </a>
</div>
