<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7c1b99bbe680 -->

# AxelFieldAxisAccessor::kind

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::kind(pluss::scribble::SlotKind kind) const
```

## What It Does

Keeps the tracks whose kind is the one given, in every registry. It is the general form behind the named shorthands [`series`](series.md), [`note`](note.md), [`timeline`](timeline.md), [`duration`](duration.md), [`mixed`](mixed.md), [`nulls`](nulls.md) and [`empty`](empty.md).

## Parameters

| Parameter | Meaning |
|---|---|
| `kind` | A `pluss::scribble::SlotKind`: `Empty`, `Null`, `Series`, `Note`, `Timeline`, `TimeIndex` or `Mixed`. |

## Returns

An `Axel` with the tracks of that kind.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Numbers.

<!-- example: scribble/reference/axel_fieldaxis/kind_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto out = data.fieldaxis().kind(pluss::scribble::SlotKind::Series);
  for (const auto& name : out.registry(0).tracks()) std::cout << name << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
id 
```
<!-- /example -->

### Example 2

Text.

<!-- example: scribble/reference/axel_fieldaxis/kind_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"city", Slot(pluss::make_note({"Accra", "Tema"}))}}),
  });
  const auto out = data.fieldaxis().kind(pluss::scribble::SlotKind::Note);
  for (const auto& name : out.registry(0).tracks()) std::cout << name << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
city 
```
<!-- /example -->

### Example 3

A track that holds more than one kind.

<!-- example: scribble/reference/axel_fieldaxis/kind_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"mixed", Slot::mix({1.0, "x"})}}),
  });
  const auto out = data.fieldaxis().kind(pluss::scribble::SlotKind::Mixed);
  for (const auto& name : out.registry(0).tracks()) std::cout << name << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
mixed 
```
<!-- /example -->

### Example 4

A kind no track has: none stay.

<!-- example: scribble/reference/axel_fieldaxis/kind_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}}),
  });
  const auto out = data.fieldaxis().kind(pluss::scribble::SlotKind::Timeline);
  std::cout << out.registry(0).nfields() << "\n";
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

<!-- example: scribble/reference/axel_fieldaxis/kind_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().kind(pluss::scribble::SlotKind::Series).registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kind: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kind: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour
- [`mixed`](mixed.md): a neighbour
- [`nulls`](nulls.md): a neighbour
- [`empty`](empty.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="like.html">
    <span class="label">Next</span>
    <span class="title">like</span>
  </a>
</div>
