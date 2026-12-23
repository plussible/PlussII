<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 331f2b541522 -->

# Slot::nt

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::SlotNoteAccessor pluss::scribble::Slot::nt() const
pluss::scribble::SlotNoteAccessor pluss::scribble::Slot::nt(const Policy::Kinds& kinds) const
```

## What It Does

Opens the text accessor: case changes, searching, splitting, padding and replacement, applied to each value.

## Parameters

| Parameter | Meaning |
|---|---|
| `kinds` | Which cells of a mixed slot to work on, for example `pluss::scribble::Policy::series_only`. Without it a mixed slot raises. |

## Returns

A `pluss::scribble::SlotNoteAccessor`.

## Errors

Raises `pluss::Error` when the values are not text.

## Practical Examples

### Example 1

Change the case.

<!-- example: scribble/reference/slot/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().upper() << "\n";
  return 0;
}
```

Output

```text
0  FIG
1  APPLE
2  FIG
ptype: Note
```
<!-- /example -->

### Example 2

Lengths and tests.

<!-- example: scribble/reference/slot/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().length() << "\n";
  std::cout << data.nt().starts("f") << "\n";
  return 0;
}
```

Output

```text
0  3
1  5
2  3
ptype: Series

0  true
1  false
2  true
ptype: Series
```
<!-- /example -->

### Example 3

Replace part of each value.

<!-- example: scribble/reference/slot/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_note({"fig", "apple", "fig"}));
  std::cout << data.nt().replace("fig", "date") << "\n";
  return 0;
}
```

Output

```text
0  date
1  apple
2  date
ptype: Note
```
<!-- /example -->

### Example 4

On a mixed slot, say which kind to work on; the other cells stay.

<!-- example: scribble/reference/slot/nt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig", 2.5});
  std::cout << data.nt(pluss::scribble::Policy::note_only).upper() << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  FIG
2  2.5
ptype: Mixed (Series, Note)
```
<!-- /example -->

### Example 5

An error: text operations need text.

<!-- example: scribble/reference/slot/nt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Slot::nt: slot kind must be Note
```
<!-- /example -->

## See Also

- [`cast`](cast.md): convert to text first
- [`extract`](extract.md): pull out parts

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nposinf.html">
    <span class="label">Previous</span>
    <span class="title">nposinf</span>
  </a>
  <a class="next-link" href="percentiles.html">
    <span class="label">Next</span>
    <span class="title">percentiles</span>
  </a>
</div>
