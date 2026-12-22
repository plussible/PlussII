<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 39444317362f -->

# AxelFieldAxisAccessor::like

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::like(std::string_view needle, bool case_sensitive = false) const
```

## What It Does

Keeps the tracks whose name contains the text, in every registry. By default the comparison is case-sensitive.

## Parameters

| Parameter | Meaning |
|---|---|
| `needle` | The text a track name must contain. |
| `case_sensitive` | True (default) matches case exactly; false ignores case. |

## Returns

An `Axel` with the matching tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Tracks that contain a word.

<!-- example: scribble/reference/axel_fieldaxis/like_1.cpp -->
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
  std::cout << data.fieldaxis().like("score").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score_a | Series | 2      | [1, 2]
score_b | Series | 2      | [3, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

Case-sensitive by default: `visits` does not match `Visits`.

<!-- example: scribble/reference/axel_fieldaxis/like_2.cpp -->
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
  std::cout << data.fieldaxis().like("visits").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
Visits | Series | 2      | [5, 6]
========================================================================================================================
```
<!-- /example -->

### Example 3

With `case_sensitive` false it does.

<!-- example: scribble/reference/axel_fieldaxis/like_3.cpp -->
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
  std::cout << data.fieldaxis().like("visits", false).registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
Visits | Series | 2      | [5, 6]
========================================================================================================================
```
<!-- /example -->

### Example 4

Nothing matches: the registries keep no tracks.

<!-- example: scribble/reference/axel_fieldaxis/like_4.cpp -->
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
  std::cout << data.fieldaxis().like("zzz").registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_fieldaxis/like_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().like("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "like: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
like: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kind.html">
    <span class="label">Previous</span>
    <span class="title">kind</span>
  </a>
  <a class="next-link" href="match.html">
    <span class="label">Next</span>
    <span class="title">match</span>
  </a>
</div>
