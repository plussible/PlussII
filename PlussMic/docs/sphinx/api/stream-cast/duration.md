<!-- pluss-hand-authored -->

# StreamCastAccessor::duration

[Back to StreamCastAccessor API Reference](../../stream_cast_accessor_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::StreamCastAccessor::duration() const
```

## What It Does

Converts the values to lengths of time. Numbers and text are both read as whole nanoseconds, so that no unit is ever guessed; the `PT1S` form that a duration prints as is not read back. The options given to `cast` say what to do with a value that cannot be read.

## Parameters

None.

## Returns

A new `Stream` of durations.

## Errors

Raises `pluss::Error` when a value cannot be read as a duration and `invalid` is `Raise`.

## Practical Examples

### Example 1

Whole numbers are read as nanoseconds.

<!-- example: kindle/reference/stream_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::series::arange(1, 4, pluss::ScalarType::Int64));
  std::cout << data.cast().duration().to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT0.000000001S
1  PT0.000000002S
2  PT0.000000003S
ptype: Duration
```
<!-- /example -->

### Example 2

Text holding whole nanoseconds.

<!-- example: kindle/reference/stream_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"1000000000", "-5"}));
  std::cout << data.cast().duration().to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT1S
1  -PT0.000000005S
ptype: Duration
```
<!-- /example -->

### Example 3

Unreadable text raises by default.

<!-- example: kindle/reference/stream_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"pear"}));
  try {
    std::cout << data.cast().duration().to_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Stream::cast(Duration): could not parse exact signed nanoseconds from 'pear'
```
<!-- /example -->

### Example 4

Ask for missing values instead.

<!-- example: kindle/reference/stream_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Stream;

int main() {
  const auto data = Stream(pluss::make_note({"1500", "pear"}));
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).duration().to_string() << "\n";
  return 0;
}
```

Output

```text
0  PT0.0000015S
1  NULL
ptype: Duration
```
<!-- /example -->

## See Also

- [`timeline`](timeline.md): convert to points in time
- [`series`](series.md): convert to numbers
- [`note`](note.md): convert to text

<div class="pluss-inline-prev-next">
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
