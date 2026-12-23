<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 44824befce70 -->

# SlotNoteAccessor::findall

[Back to SlotNoteAccessor API Reference](../../slot_note_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::findall(std::string_view pattern) const
pluss::scribble::Registry pluss::scribble::SlotNoteAccessor::findall(std::string_view pattern, const pluss::table::TextOptions& options) const
```

## What It Does

Finds every match of a pattern in the text of each slot and returns the matches as new keys named `match_0`, `match_1`, ...: the first match of each text under the first key, the second under the next, and so on. A text with fewer matches leaves the later keys missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `pattern` | The regular expression to find. |
| `options` | The one-argument form reads `pattern` as a regular expression. With a `TextOptions` the pattern is plain text unless `regex` is true; `case_sensitive` (default true) and `limit` (the most matches for each text; `-1`, the default, keeps all) apply. The new keys are always named `match_N`. |

## Returns

A `Registry`

## Errors

Raises `pluss::Error` when the slot holds anything other than text, and when the slot was declared without a value.

## Practical Examples

### Example 1

Finds every run of digits.

<!-- example: scribble/reference/slot_note/findall_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a1b22", "c333", "none"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=3
------------------------------------------------------------------------------------------------------------------------
track   | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
match_0 | Note  | 3      | [1, 333, NULL]
match_1 | Note  | 3      | [22, NULL, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 2

Finds letters without regard to case.

<!-- example: scribble/reference/slot_note/findall_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"aBc", "Dd1"}));
  std::cout << data.nt().findall("[a-c]", {.regex = true, .case_sensitive = false}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
match_0 | Note  | 2      | [a, NULL]
match_1 | Note  | 2      | [B, NULL]
match_2 | Note  | 2      | [c, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

Limits how many matches are kept for each text.

<!-- example: scribble/reference/slot_note/findall_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"a1b22c333", "x9"}));
  std::cout << data.nt().findall("[0-9]+", {.regex = true, .limit = 2}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
match_0 | Note  | 2      | [1, 9]
match_1 | Note  | 2      | [22, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

A pattern that does not match anything gives no match keys.

<!-- example: scribble/reference/slot_note/findall_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"abc", "def"}));
  std::cout << data.nt().findall("[0-9]+") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=0
states=0
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
========================================================================================================================
```
<!-- /example -->

### Example 5

A slot that mixes text and numbers cannot be expanded, so the call raises.

<!-- example: scribble/reference/slot_note/findall_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({"a-b", 1.0});
  try {
    std::cout << data.nt().findall("[0-9]+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "findall: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
findall: Slot::nt: slot kind must be Note
```
<!-- /example -->

## See Also

- [`SlotNoteAccessor`](../../slot_note_accessor_api_reference)
