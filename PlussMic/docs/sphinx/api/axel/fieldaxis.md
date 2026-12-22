<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fc7f6b57c74c -->

# Axel::fieldaxis

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
pluss::scribble::AxelFieldAxisAccessor pluss::scribble::Axel::fieldaxis() const
```

## What It Does

Returns the accessor that acts on the track names rather than on the values: it selects tracks by a pattern, and converts the track names to another kind. See [`AxelFieldAxisAccessor`](../../axel_fieldaxis_accessor_api_reference).

## Parameters

None.

## Returns

An `AxelFieldAxisAccessor`.

## Errors

Raises `pluss::Error` when the axel was declared without a value.

## Practical Examples

### Example 1

Keep the tracks whose name contains a word.

<!-- example: scribble/reference/axel/fieldaxis_1.cpp -->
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
  std::cout << data.fieldaxis().like("sc").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep the tracks that start with a prefix.

<!-- example: scribble/reference/axel/fieldaxis_2.cpp -->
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
  std::cout << data.fieldaxis().prefix("vis").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
visits | Series | 3      | [10, 20, 30]
========================================================================================================================
```
<!-- /example -->

### Example 3

Keep the tracks that end with a suffix.

<!-- example: scribble/reference/axel/fieldaxis_3.cpp -->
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
  std::cout << data.fieldaxis().suffix("ore").registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=3
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score | Series | 3      | [3, 1, 4]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel/fieldaxis_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.fieldaxis().like("sc").registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fieldaxis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fieldaxis: Axel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tracks`](tracks.md): keep named tracks
- [`drop`](drop.md): remove tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ffill.html">
    <span class="label">Previous</span>
    <span class="title">ffill</span>
  </a>
  <a class="next-link" href="fillabsent.html">
    <span class="label">Next</span>
    <span class="title">fillabsent</span>
  </a>
</div>
