<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 81f63cfd89ab -->

# AxelFieldAxisAccessor::note

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::note() const
```

## What It Does

Keeps the tracks that hold text, in every registry.

## Parameters

None.

## Returns

An `Axel` with the text tracks only.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Keep the text track.

<!-- example: scribble/reference/axel_fieldaxis/note_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score_a", Slot(pluss::make_series({1.0, 2.0}))}, {"score_b", Slot(pluss::make_series({3.0, 4.0}))}, {"Visits", Slot(pluss::make_series({5.0, 6.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  std::cout << data.fieldaxis().note().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note  | 2      | [Accra, Tema]
========================================================================================================================
```
<!-- /example -->

### Example 2

No text tracks: none stay.

<!-- example: scribble/reference/axel_fieldaxis/note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  std::cout << data.fieldaxis().note().registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

Several text tracks.

<!-- example: scribble/reference/axel_fieldaxis/note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"x"}))}, {"b", Slot(pluss::make_note({"y"}))}, {"c", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().note().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype | states | preview
------------------------------------------------------------------------------------------------------------------------
a     | Note  | 1      | [x]
b     | Note  | 1      | [y]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_fieldaxis/note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().note().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mixed.html">
    <span class="label">Previous</span>
    <span class="title">mixed</span>
  </a>
  <a class="next-link" href="nulls.html">
    <span class="label">Next</span>
    <span class="title">nulls</span>
  </a>
</div>
