<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fba42e1dd254 -->

# Slot::kind

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
SlotKind pluss::scribble::Slot::kind() const
```

## What It Does

Gives the family of values held: numbers, text, times or durations, or a mix of them. Use it to branch before calling a method that only one family supports.

## Parameters

None.

## Returns

A `pluss::scribble::SlotKind`: `Series`, `Note`, `Timeline`, `Duration` or `Mixed`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

Numbers and text.

<!-- example: scribble/reference/slot/kind_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Series) << "\n";
  const auto words = Slot(pluss::make_note({"a"}));
  std::cout << std::boolalpha << (words.kind() == pluss::scribble::SlotKind::Note) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 2

Times and durations.

<!-- example: scribble/reference/slot/kind_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_timeline({"2025-01-01", "2025-06-15"}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Timeline) << "\n";
  const auto spans = Slot(pluss::duration::nanos({5}, {1}));
  std::cout << std::boolalpha << (spans.kind() == pluss::scribble::SlotKind::Duration) << "\n";
  return 0;
}
```

Output

```text
true
true
```
<!-- /example -->

### Example 3

A slot may hold more than one kind.

<!-- example: scribble/reference/slot/kind_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Mixed) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

A column whose values are all missing keeps its kind.

<!-- example: scribble/reference/slot/kind_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a"}), pluss::make_series({false}));
  std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Note) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 5

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/kind_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << std::boolalpha << (data.kind() == pluss::scribble::SlotKind::Series) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kind: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptype`](ptype.md): the kind as a word
- [`dtype`](dtype.md): the stored number type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="kindelize.html">
    <span class="label">Next</span>
    <span class="title">kindelize</span>
  </a>
</div>
