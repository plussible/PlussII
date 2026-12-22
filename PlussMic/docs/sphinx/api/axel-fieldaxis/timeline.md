<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c82a2a3eebc7 -->

# AxelFieldAxisAccessor::timeline

[Back to AxelFieldAxisAccessor API Reference](../../axel_fieldaxis_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelFieldAxisAccessor::timeline() const
```

## What It Does

Keeps the tracks that hold points in time, in every registry.

## Parameters

None.

## Returns

An `Axel` with the timeline tracks only.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Keep the time track.

<!-- example: scribble/reference/axel_fieldaxis/timeline_1.cpp -->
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
  std::cout << data.fieldaxis().timeline().registry(0) << "\n";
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
when  | Timeline | 1      | [2024-01-31 09:15:30]
========================================================================================================================
```
<!-- /example -->

### Example 2

No time tracks: none stay.

<!-- example: scribble/reference/axel_fieldaxis/timeline_2.cpp -->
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
  std::cout << data.fieldaxis().timeline().registry(0).nfields() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

A duration is not a point in time.

<!-- example: scribble/reference/axel_fieldaxis/timeline_3.cpp -->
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
  std::cout << data.fieldaxis().timeline().registry(0).nfields() << "\n";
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

<!-- example: scribble/reference/axel_fieldaxis/timeline_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().timeline().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "timeline: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
timeline: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`like`](like.md): a neighbour
- [`match`](match.md): a neighbour
- [`prefix`](prefix.md): a neighbour
- [`suffix`](suffix.md): a neighbour
- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="suffix.html">
    <span class="label">Previous</span>
    <span class="title">suffix</span>
  </a>
</div>
