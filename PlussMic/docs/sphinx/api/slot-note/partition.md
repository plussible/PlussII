<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b37863027d8f -->

# SlotNoteAccessor::partition

[Back to SlotNoteAccessor API Reference](../../slot_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::partition(std::string_view separator, std::string prefix = "part") const
```

## What It Does

Cuts the text of each slot at the first separator and returns three new keys: what comes before it, the separator itself and what comes after it. A text without the separator keeps all of it under the first key and leaves the other two empty. Use `split` to cut at every separator.

## Parameters

| Parameter | Meaning |
|---|---|
| `separator` | The text to cut at. |
| `prefix` | The start of the new key names; an underscore and the index of the part follow. Default `part`, giving `part_0`, `part_1`, `part_2`. |

## Returns

A `Registry`

## Errors

Raises `pluss::Error` when the slot holds anything other than text, and when the slot was declared without a value.

## Practical Examples

### Example 1

Splits each text at the first separator.

<!-- example: scribble/reference/slot_note/partition_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().partition("-") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
part_0 | Note  | 3      | [a, d, f]
part_1 | Note  | 3      | [-, -, ]
part_2 | Note  | 3      | [b-c, e, ]
========================================================================================================================
```
<!-- /example -->

### Example 2

Names the new keys with another prefix.

<!-- example: scribble/reference/slot_note/partition_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().partition("-", "piece") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track   | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
piece_0 | Note  | 3      | [a, d, f]
piece_1 | Note  | 3      | [-, -, ]
piece_2 | Note  | 3      | [b-c, e, ]
========================================================================================================================
```
<!-- /example -->

### Example 3

A text without the separator keeps all of it in the first piece.

<!-- example: scribble/reference/slot_note/partition_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().partition("-") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
part_0 | Note  | 2      | [abc, def]
part_1 | Note  | 2      | [, ]
part_2 | Note  | 2      | [, ]
========================================================================================================================
```
<!-- /example -->

### Example 4

A slot that mixes text and numbers cannot be expanded, so the call raises.

<!-- example: scribble/reference/slot_note/partition_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({"a-b", 1.0});
  try {
    std::cout << data.nt().partition("-") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "partition: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
partition: Slot::nt: slot kind must be Note
```
<!-- /example -->

## See Also

- [`SlotNoteAccessor`](../../slot_note_accessor_api_reference)
