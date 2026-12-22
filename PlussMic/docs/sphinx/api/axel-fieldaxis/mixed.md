<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9bc27f7d7ff8 -->

# AxelFieldAxisAccessor::mixed

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::mixed() const
```

## What It Does

Keeps the tracks that hold more than one kind of value, in every registry. These are the tracks that stop an axel from becoming an archive with [`kindelize`](../axel/kindelize.md).

## Parameters

None.

## Returns

An `Axel` with the mixed tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Find the mixed track.

<!-- example: scribble/reference/axel_fieldaxis/mixed_1.cpp -->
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
  const auto out = data.fieldaxis().mixed();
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

### Example 2

Uniform tracks are not mixed.

<!-- example: scribble/reference/axel_fieldaxis/mixed_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"score", Slot(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Slot(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Registry({{"score", Slot(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Slot(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  const auto out = data.fieldaxis().mixed();
  std::cout << out.registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A track of numbers and missing values is not mixed.

<!-- example: scribble/reference/axel_fieldaxis/mixed_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_series({1.0, 2.0}), pluss::make_series({true, false}))}}),
  });
  const auto out = data.fieldaxis().mixed();
  std::cout << out.registry(0).nfields() << "\n";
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

<!-- example: scribble/reference/axel_fieldaxis/mixed_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().mixed().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "mixed: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
mixed: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`kind`](kind.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour
- [`nulls`](nulls.md): a neighbour
- [`empty`](empty.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="match.html">
    <span class="label">Previous</span>
    <span class="title">match</span>
  </a>
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
