<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7f0e0a23d2be -->

# Stream::ptype

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
std::string pluss::kindle::Stream::ptype() const
```

## What It Does

Gives the kind of values held as a word, for messages and printed summaries.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Each family has its word.

<!-- example: kindle/reference/stream/ptype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ptype() << "\n";
  const auto words = Stream(pluss::make_note({"a"}));
  std::cout << words.ptype() << "\n";
  return 0;
}
```

Output

```text
Series
Note
```
<!-- /example -->

### Example 2

Times and durations.

<!-- example: kindle/reference/stream/ptype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.ptype() << "\n";
  const auto spans = Stream(pluss::duration::nanos({5}, {1}));
  std::cout << spans.ptype() << "\n";
  return 0;
}
```

Output

```text
Timeline
Duration
```
<!-- /example -->

### Example 3

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/ptype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.ptype() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ptype: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): the same answer as a value to compare
- [`dtype`](dtype.md): the stored type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>
