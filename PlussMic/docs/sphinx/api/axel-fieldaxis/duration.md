<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ac2a401413ea -->

# AxelFieldAxisAccessor::duration

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::duration() const
```

## What It Does

Keeps the tracks that hold lengths of time, in every registry.

## Parameters

None.

## Returns

An `Axel` with the duration tracks only.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Keep the duration track.

<!-- example: scribble/reference/axel_fieldaxis/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"took", Slot(pluss::duration::seconds(std::vector<std::int64_t>{30}))}, {"score", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().duration().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=1
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
took  | Duration | 1      | [PT30S]
========================================================================================================================
```
<!-- /example -->

### Example 2

No duration tracks: none stay.

<!-- example: scribble/reference/axel_fieldaxis/duration_2.cpp -->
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
  std::cout << data.fieldaxis().duration().registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A point in time is not a duration.

<!-- example: scribble/reference/axel_fieldaxis/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"when", Slot(pluss::make_timeline({"2024-01-31T09:15:30Z"}))}, {"score", Slot(pluss::make_series({1.0}))}}),
  });
  std::cout << data.fieldaxis().duration().registry(0).nfields() << "\n";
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

<!-- example: scribble/reference/axel_fieldaxis/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().duration().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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

<div class="pluss-inline-prev-next">
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>
