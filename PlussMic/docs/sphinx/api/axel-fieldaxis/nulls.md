<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 59f09b8135ee -->

# AxelFieldAxisAccessor::nulls

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::nulls() const
```

## What It Does

Keeps the tracks whose every value is missing, in every registry. A track with some missing values and some present ones is not kept.

## Parameters

None.

## Returns

An `Axel` with the all-missing tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Find the all-missing track.

<!-- example: scribble/reference/axel_fieldaxis/nulls_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"id", Slot(pluss::make_series({1.0, 2.0}))}, {"all_null", Slot::mix({pluss::series::null, pluss::series::null})}}),
  });
  const auto out = data.fieldaxis().nulls();
  for (const auto& name : out.registry(0).tracks()) std::cout << name << " ";
  std::cout << "\n";
  return 0;
}
```

Output

```text
all_null 
```
<!-- /example -->

### Example 2

Some missing values are not enough.

<!-- example: scribble/reference/axel_fieldaxis/nulls_2.cpp -->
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
  const auto out = data.fieldaxis().nulls();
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

No missing values: none stay.

<!-- example: scribble/reference/axel_fieldaxis/nulls_3.cpp -->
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
  const auto out = data.fieldaxis().nulls();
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

<!-- example: scribble/reference/axel_fieldaxis/nulls_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().nulls().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nulls: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nulls: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
- [`mixed`](mixed.md): a neighbour
- [`empty`](empty.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="prefix.html">
    <span class="label">Next</span>
    <span class="title">prefix</span>
  </a>
</div>
