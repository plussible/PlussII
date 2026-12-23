<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9484df9f3135 -->

# SlotNoteAccessor::indicate

[Back to SlotNoteAccessor API Reference](../../slot_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::indicate(std::string_view delimiter = "|", std::string prefix = "") const
```

## What It Does

Reads the text of each slot as a list of items and returns one new key for each distinct item, true where the item is in the text and false elsewhere.

## Parameters

| Parameter | Meaning |
|---|---|
| `delimiter` | The text that separates the items. Default `"|"`. |
| `prefix` | The start of each new key name; the item follows. Default empty. |

## Returns

A `Registry`

## Errors

Raises `pluss::Error` when the slot holds anything other than text, and when the slot was declared without a value.

## Practical Examples

### Example 1

One true-or-false key for each item that appears.

<!-- example: scribble/reference/slot_note/indicate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"red|blue", "blue", "green|red"}));
  std::cout << data.nt().indicate() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
blue  | Series | 3      | [true, true, false]
green | Series | 3      | [false, false, true]
red   | Series | 3      | [true, false, true]
========================================================================================================================
```
<!-- /example -->

### Example 2

Another delimiter between the items.

<!-- example: scribble/reference/slot_note/indicate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"red,blue", "blue", "green,red"}));
  std::cout << data.nt().indicate(",") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
blue  | Series | 3      | [true, true, false]
green | Series | 3      | [false, false, true]
red   | Series | 3      | [true, false, true]
========================================================================================================================
```
<!-- /example -->

### Example 3

A prefix for the new key names.

<!-- example: scribble/reference/slot_note/indicate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"red|blue", "blue", "green|red"}));
  std::cout << data.nt().indicate("|", "is_") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track    | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
is_blue  | Series | 3      | [true, true, false]
is_green | Series | 3      | [false, false, true]
is_red   | Series | 3      | [true, false, true]
========================================================================================================================
```
<!-- /example -->

### Example 4

A slot that mixes text and numbers cannot be expanded, so the call raises.

<!-- example: scribble/reference/slot_note/indicate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({"a-b", 1.0});
  try {
    std::cout << data.nt().indicate() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "indicate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
indicate: Slot::nt: slot kind must be Note
```
<!-- /example -->

## See Also

- [`SlotNoteAccessor`](../../slot_note_accessor_api_reference)
