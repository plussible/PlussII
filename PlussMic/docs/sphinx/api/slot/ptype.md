<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7f0e0a23d2be -->

# Slot::ptype

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::string pluss::scribble::Slot::ptype() const
```

## What It Does

Gives the kind of values held as a word, for messages and printed summaries.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Each family has its word.

<!-- example: scribble/reference/slot/ptype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.ptype() << "\n";
  const auto words = Slot(pluss::make_note({"a"}));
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

<!-- example: scribble/reference/slot/ptype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << data.ptype() << "\n";
  const auto spans = Slot(pluss::duration::nanos({5}, {1}));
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

A mixed slot.

<!-- example: scribble/reference/slot/ptype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.ptype() << "\n";
  return 0;
}
```

Output

```text
Mixed
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/ptype_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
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
ptype: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
  <a class="next-link" href="push.html">
    <span class="label">Next</span>
    <span class="title">push</span>
  </a>
</div>
