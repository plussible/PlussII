<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 678809cae275 -->

# Stream::cast

[Back to Stream API Reference](../../stream_api_reference)

## Signature

```cpp
pluss::kindle::StreamCastAccessor pluss::kindle::Stream::cast() const
pluss::kindle::StreamCastAccessor pluss::kindle::Stream::cast(const pluss::table::ShelfCastOptions& options) const
pluss::kindle::Stream pluss::kindle::Stream::cast(pluss::table::ShelfCastTarget target, std::optional<pluss::codem::ScalarType> series_dtype = std::nullopt) const
pluss::kindle::Stream pluss::kindle::Stream::cast(pluss::table::ShelfCastTarget target, const pluss::table::ShelfCastOptions& options) const
```

## What It Does

Changes the kind of the values: text to numbers, times or durations, and back. Without a target it returns a cast accessor whose `series`, `note`, `timeline` and `duration` methods do the conversion.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::table::ShelfCastOptions`: `series_dtype` (the number type wanted), `format` (how times are written), `invalid` (`Raise`, the default, or `Null`). |
| `target` | `Series`, `Note`, `Timeline` or `Duration`. |
| `series_dtype` | The number type when the target is `Series`. |

## Returns

A `pluss::kindle::StreamCastAccessor`, or a new `Stream` when a target is given.

## Errors

Raises `pluss::Error` when the stream was declared without a value.

## Practical Examples

### Example 1

Text to numbers.

<!-- example: kindle/reference/stream/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"1.5", "2"}));
  std::cout << data.cast().series().to_string() << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  2
ptype: Series
```
<!-- /example -->

### Example 2

Numbers to text.

<!-- example: kindle/reference/stream/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(2).cast().note().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
ptype: Note
```
<!-- /example -->

### Example 3

Text to times, with the format spelled out.

<!-- example: kindle/reference/stream/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"15/06/2025"}));
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline().to_string() << "\n";
  return 0;
}
```

Output

```text
0  2025-06-15
ptype: Timeline
```
<!-- /example -->

### Example 4

Unreadable text becomes missing when asked for.

<!-- example: kindle/reference/stream/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"3", "pear"}));
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series().to_string() << "\n";
  return 0;
}
```

Output

```text
0  3
1  NULL
ptype: Series
```
<!-- /example -->

### Example 5

An error: by default unreadable text raises.

<!-- example: kindle/reference/stream/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"pear"}));
  try {
    std::cout << data.cast().series().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  NULL
ptype: Series
```
<!-- /example -->

### Example 6

The target can be named as a value, with the number type.

<!-- example: kindle/reference/stream/cast_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"7"}));
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, pluss::ScalarType::Int64).to_string() << "\n";
  return 0;
}
```

Output

```text
0  7
ptype: Series
```
<!-- /example -->

### Example 7

Or with the options.

<!-- example: kindle/reference/stream/cast_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"7"}));
  std::cout << data.cast(pluss::table::ShelfCastTarget::Series, pluss::table::ShelfCastOptions{}).to_string() << "\n";
  return 0;
}
```

Output

```text
0  7
ptype: Series
```
<!-- /example -->

### Example 8

An error: a stream declared without a value cannot be used.

<!-- example: kindle/reference/stream/cast_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const Stream data;
  try {
    std::cout << data.cast().note().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Stream: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`astype`](astype.md): change only the number type
- [`kind`](kind.md): the current kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bucketize.html">
    <span class="label">Previous</span>
    <span class="title">bucketize</span>
  </a>
  <a class="next-link" href="catify.html">
    <span class="label">Next</span>
    <span class="title">catify</span>
  </a>
</div>
