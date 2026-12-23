<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 067afd85abe9 -->

# Slot::as_timeline

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::Timeline pluss::scribble::Slot::as_timeline() const
```

## What It Does

Gives the values as a `pluss::Timeline`. Use it when you know the slot holds that kind; `kind` tells you.

## Parameters

None.

## Returns

A `pluss::Timeline`.

## Errors

Raises `pluss::Error` when the slot holds another kind, holds several kinds, or was declared without a value.

## Practical Examples

### Example 1

Take the column out to use it with functions that work on it.

<!-- example: scribble/reference/slot/as_timeline_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.as_timeline() << "\n";
  return 0;
}
```

Output

```text
Timeline(shape=[2], tz=UTC)
[ 2025-01-01 00:00:00, 2025-06-15 00:00:00 ]
```
<!-- /example -->

### Example 2

A selection gives just those values.

<!-- example: scribble/reference/slot/as_timeline_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.head(1).as_timeline() << "\n";
  return 0;
}
```

Output

```text
Timeline(shape=[1], tz=UTC)
[ 2025-01-01 00:00:00 ]
```
<!-- /example -->

### Example 3

An error: the values are of another kind.

<!-- example: scribble/reference/slot/as_timeline_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.as_timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_timeline: Slot: payload is not Timeline
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/as_timeline_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_timeline() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_timeline: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): which kind is held
- [`tabelize`](tabelize.md): the values as a column of any kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_series.html">
    <span class="label">Previous</span>
    <span class="title">as_series</span>
  </a>
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>
