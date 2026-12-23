<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: cae749be54f9 -->

# SlotNoteAccessor::split

[Back to SlotNoteAccessor API Reference](../../slot_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::split(std::string_view delimiter, std::int64_t limit = -1, std::string prefix = "part") const
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::split(std::string_view pattern, const pluss::table::TextOptions& options) const
```

## What It Does

Cuts the text of each slot at a delimiter, or at a pattern, and returns the pieces as new keys in a catalog: the first piece of every text under the first key, the second under the next, and so on. Use `partition` for a cut at the first separator only.

## Parameters

| Parameter | Meaning |
|---|---|
| `delimiter` | The text to cut at. |
| `limit` | The most cuts for each text; the rest of the text stays in the last piece. `-1` (default) cuts at every delimiter. |
| `prefix` | The start of the new key names; an underscore and the index of the piece follow. Default `part`, giving `part_0`, `part_1`, .... |
| `pattern`, `options` | A pattern to cut at, with a `TextOptions`: `regex` reads the pattern as a regular expression (default false, plain text), `case_sensitive` (default true), `limit` and `prefix` as above. |

## Returns

A `Registry`

## Errors

Raises `pluss::Error` when the slot holds anything other than text, and when the slot was declared without a value.

## Practical Examples

### Example 1

Cuts every text at each delimiter.

<!-- example: scribble/reference/slot_note/split_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().split("-") << "\n";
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
part_1 | Note  | 3      | [b, e, NULL]
part_2 | Note  | 3      | [c, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 2

Limits the number of cuts; the rest of the text stays in the last piece.

<!-- example: scribble/reference/slot_note/split_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().split("-", 1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
part_0 | Note  | 3      | [a, d, f]
part_1 | Note  | 3      | [b-c, e, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

Names the new keys with another prefix.

<!-- example: scribble/reference/slot_note/split_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b-c", "d-e", "f"}));
  std::cout << data.nt().split("-", -1, "piece") << "\n";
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
piece_1 | Note  | 3      | [b, e, NULL]
piece_2 | Note  | 3      | [c, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

Cuts at a pattern: `regex` reads the first argument as a regular expression and `prefix` names the keys.

<!-- example: scribble/reference/slot_note/split_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a-b;c", "d;e", "f"}));
  std::cout << data.nt().split("[-;]", {.regex = true, .prefix = "p"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
p_0   | Note  | 3      | [a, d, f]
p_1   | Note  | 3      | [b, e, NULL]
p_2   | Note  | 3      | [c, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 5

Cuts at a pattern without regard to case.

<!-- example: scribble/reference/slot_note/split_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"aXbxc", "dXe"}));
  std::cout << data.nt().split("x", {.regex = true, .case_sensitive = false}) << "\n";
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
part_0 | Note  | 2      | [a, d]
part_1 | Note  | 2      | [b, e]
part_2 | Note  | 2      | [c, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 6

A slot that mixes text and numbers cannot be expanded, so the call raises.

<!-- example: scribble/reference/slot_note/split_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({"a-b", 1.0});
  try {
    std::cout << data.nt().split("-") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "split: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
split: Slot::nt: slot kind must be Note
```
<!-- /example -->

## See Also

- [`SlotNoteAccessor`](../../slot_note_accessor_api_reference)
