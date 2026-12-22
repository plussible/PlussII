<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 47d6b7b8967f -->

# AxelFieldAxisAccessor::prefix

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::prefix(std::string_view token) const
```

## What It Does

Keeps the tracks whose name starts with the text, in every registry.

## Parameters

| Parameter | Meaning |
|---|---|
| `prefix` | The text a track name must start with. |

## Returns

An `Axel` with the matching tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Tracks that start with a word.

<!-- example: scribble/reference/axel_fieldaxis/prefix_1.cpp -->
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
  std::cout << data.fieldaxis().prefix("score").registry(0) << "\n";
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

The comparison is case-sensitive.

<!-- example: scribble/reference/axel_fieldaxis/prefix_2.cpp -->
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
  std::cout << data.fieldaxis().prefix("visits").registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A prefix that fits no track keeps none.

<!-- example: scribble/reference/axel_fieldaxis/prefix_3.cpp -->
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
  std::cout << data.fieldaxis().prefix("zzz").registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_fieldaxis/prefix_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().prefix("a").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prefix: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prefix: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="nulls.html">
    <span class="label">Previous</span>
    <span class="title">nulls</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>
