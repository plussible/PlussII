<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 15be43c013b7 -->

# Slot::cast

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotCastAccessor pluss::scribble::Slot::cast() const
pluss::scribble::SlotCastAccessor pluss::scribble::Slot::cast(const pluss::table::ShelfCastOptions& options) const
```

## What It Does

Changes the kind of the values: text to numbers, times or durations, and back. Without a target it returns a cast accessor whose `series`, `note`, `timeline` and `duration` methods do the conversion.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | `pluss::table::ShelfCastOptions`: `series_dtype` (the number type wanted), `format` (how times are written), `invalid` (`Raise`, the default, or `Null`). |

## Returns

`pluss::scribble::SlotCastAccessor`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Text to numbers.

<!-- example: scribble/reference/slot/cast_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"1.5", "2"}));
  std::cout << data.cast().series() << "\n";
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

<!-- example: scribble/reference/slot/cast_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.head(2).cast().note() << "\n";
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

<!-- example: scribble/reference/slot/cast_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"15/06/2025"}));
  pluss::table::ShelfCastOptions options;
  options.format = "%d/%m/%Y";
  std::cout << data.cast(options).timeline() << "\n";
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

<!-- example: scribble/reference/slot/cast_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"3", "pear"}));
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).series() << "\n";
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

<!-- example: scribble/reference/slot/cast_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"pear"}));
  try {
    std::cout << data.cast().series() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
0  NULL
ptype: Null
```
<!-- /example -->

### Example 6

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/cast_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.cast().note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "cast: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
cast: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
  <a class="next-link" href="clip.html">
    <span class="label">Next</span>
    <span class="title">clip</span>
  </a>
</div>
