<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7b586c4ae23f -->

# Slot::as_duration

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::Duration pluss::scribble::Slot::as_duration() const
```

## What It Does

Gives the values as a `pluss::Duration`. Use it when you know the slot holds that kind; `kind` tells you.

## Parameters

None.

## Returns

A `pluss::Duration`.

## Errors

Raises `pluss::Error` when the slot holds another kind, holds several kinds, or was declared without a value.

## Practical Examples

### Example 1

Take the column out to use it with functions that work on it.

<!-- example: scribble/reference/slot/as_duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::duration::nanos({1000000000, 60000000000}, {2}));
  std::cout << data.as_duration() << "\n";
  return 0;
}
```

Output

```text
Duration(shape=[2], dim=1, numel=2)
[ 0 days 00:00:01.000000000, 0 days 00:01:00.000000000 ]
```
<!-- /example -->

### Example 2

A selection gives just those values.

<!-- example: scribble/reference/slot/as_duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::duration::nanos({1000000000, 60000000000}, {2}));
  std::cout << data.head(1).as_duration() << "\n";
  return 0;
}
```

Output

```text
Duration(shape=[1], dim=1, numel=1)
[ 0 days 00:00:01.000000000 ]
```
<!-- /example -->

### Example 3

An error: the values are of another kind.

<!-- example: scribble/reference/slot/as_duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.as_duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_duration: Slot: payload is not Duration
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/as_duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_duration() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_duration: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): which kind is held
- [`tabelize`](tabelize.md): the values as a column of any kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="arrange.html">
    <span class="label">Previous</span>
    <span class="title">arrange</span>
  </a>
  <a class="next-link" href="as_note.html">
    <span class="label">Next</span>
    <span class="title">as_note</span>
  </a>
</div>
