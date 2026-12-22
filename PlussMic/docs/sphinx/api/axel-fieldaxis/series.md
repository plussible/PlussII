<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e1cd1faf5b2 -->

# AxelFieldAxisAccessor::series

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::series() const
```

## What It Does

Keeps the tracks that hold numbers, in every registry.

## Parameters

None.

## Returns

An `Axel` with the numeric tracks only.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Drop the text track.

<!-- example: scribble/reference/axel_fieldaxis/series_1.cpp -->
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
  std::cout << data.fieldaxis().series().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=3
states=2
------------------------------------------------------------------------------------------------------------------------
track   | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score_a | Series | 2      | [1, 2]
score_b | Series | 2      | [3, 4]
Visits  | Series | 2      | [5, 6]
========================================================================================================================
```
<!-- /example -->

### Example 2

All tracks numeric: nothing is dropped.

<!-- example: scribble/reference/axel_fieldaxis/series_2.cpp -->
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
  std::cout << data.fieldaxis().series().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 2      | [1, 2]
========================================================================================================================
```
<!-- /example -->

### Example 3

Only text tracks: none stay.

<!-- example: scribble/reference/axel_fieldaxis/series_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"city", Slot(pluss::make_note({"Accra"}))}}),
  });
  std::cout << data.fieldaxis().series().registry(0).nfields() << "\n";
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

<!-- example: scribble/reference/axel_fieldaxis/series_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().series().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "series: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
series: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prefix.html">
    <span class="label">Previous</span>
    <span class="title">prefix</span>
  </a>
  <a class="next-link" href="suffix.html">
    <span class="label">Next</span>
    <span class="title">suffix</span>
  </a>
</div>
