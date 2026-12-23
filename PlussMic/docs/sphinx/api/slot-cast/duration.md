<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e54af7afcdcc -->

# SlotCastAccessor::duration

[Back to SlotCastAccessor API Reference](../../slot_cast_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::SlotCastAccessor::duration() const
```

## What It Does

Converts the values to lengths of time. Numbers are read as whole nanoseconds. Text is read as whole nanoseconds or in the ISO 8601 form that a duration prints as (`PT1S`, `-PT1M30S`, `P2DT3H`, `PT1.5S`), so that printing a duration and casting the text back gives the same duration. Text with abbreviated units such as `1s` is refused, because no unit is guessed, and so are years and months, which have no fixed length. The options given to `cast` say what to do with a value that cannot be read.

## Parameters

None.

## Returns

A new `Slot` of durations.

## Errors

Raises `pluss::Error` when a value cannot be read as a duration and `invalid` is `Raise`.

## Practical Examples

### Example 1

Whole numbers are read as nanoseconds.

<!-- example: scribble/reference/slot_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::series::arange(1, 4, pluss::ScalarType::Int64));
  std::cout << data.cast().duration() << "\n";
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

<!-- example: scribble/reference/slot_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"1000000000", "-5"}));
  std::cout << data.cast().duration() << "\n";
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

<!-- example: scribble/reference/slot_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"pear"}));
  try {
    std::cout << data.cast().duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Slot::cast(Duration): could not parse exact signed nanoseconds from 'pear'
```
<!-- /example -->

### Example 4

Ask for missing values instead.

<!-- example: scribble/reference/slot_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"1500", "pear"}));
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).duration() << "\n";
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

### Example 5

Text in the form a duration prints as is read back exactly.

<!-- example: scribble/reference/slot_cast/duration_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto spans = Slot(pluss::duration::nanos(std::vector<std::int64_t>{1'000'000'000LL, -90'000'000'000LL, 183'600'000'000'000LL}));
  const auto text = spans.cast().note();
  const auto back = text.cast().duration();
  std::cout << text.to_string() << "\n" << back.to_string() << "\n";
  std::cout << std::boolalpha << (back.to_string() == spans.to_string()) << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Slot",
  "defined": true,
  "size": 3,
  "values": [
    "Note[numel=1]",
    "Note[numel=1]",
    "Note[numel=1]"
  ]
}
{
  "_type": "Slot",
  "defined": true,
  "size": 3,
  "values": [
    "Duration[numel=1]",
    "Duration[numel=1]",
    "Duration[numel=1]"
  ]
}
true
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
