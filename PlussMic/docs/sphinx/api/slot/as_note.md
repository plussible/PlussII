<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d913b53300d9 -->

# Slot::as_note

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::Note pluss::scribble::Slot::as_note() const
```

## What It Does

Gives the values as a `pluss::Note`. Use it when you know the slot holds that kind; `kind` tells you.

## Parameters

None.

## Returns

A `pluss::Note`.

## Errors

Raises `pluss::Error` when the slot holds another kind, holds several kinds, or was declared without a value.

## Practical Examples

### Example 1

Take the column out to use it with functions that work on it.

<!-- example: scribble/reference/slot/as_note_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.as_note() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[3], dim=1, numel=3, encoding=utf8)
["fig", "apple", "fig"]
```
<!-- /example -->

### Example 2

A selection gives just those values.

<!-- example: scribble/reference/slot/as_note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.head(1).as_note() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[1], dim=1, numel=1, encoding=utf8)
["fig"]
```
<!-- /example -->

### Example 3

The column that comes back does not say which values are missing, and what sits at a missing position means nothing; use `notnull` for that.

<!-- example: scribble/reference/slot/as_note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "pear"}), pluss::make_series({true, false}));
  std::cout << data.as_note() << "\n";
  std::cout << data.notnull() << "\n";
  return 0;
}
```

Output

```text
Note(shape=[2], dim=1, numel=2, encoding=utf8)
["fig", ""]
0  true
1  false
ptype: Series
```
<!-- /example -->

### Example 4

An error: the values are of another kind.

<!-- example: scribble/reference/slot/as_note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.as_note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_note: Slot: payload is not Note
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/as_note_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.as_note() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "as_note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
as_note: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`kind`](kind.md): which kind is held
- [`tabelize`](tabelize.md): the values as a column of any kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_duration.html">
    <span class="label">Previous</span>
    <span class="title">as_duration</span>
  </a>
  <a class="next-link" href="as_series.html">
    <span class="label">Next</span>
    <span class="title">as_series</span>
  </a>
</div>
