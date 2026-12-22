<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1e1cd1faf5b2 -->

# AxelCastAccessor::series

[Back to AxelCastAccessor API Reference](../../axel_cast_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelCastAccessor::series() const
```

## What It Does

Reads the values of every track as numbers. Text is parsed; numbers stay numbers.

## Parameters

None.

## Returns

An `Axel` of numeric tracks.

## Errors

Raises `pluss::Error` when the axel was declared without a value. Text that is not a number becomes missing.

## Practical Examples

### Example 1

Text as numbers.

<!-- example: scribble/reference/axel_cast/series_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "2.5"}))}}),
      Registry({{"a", Slot(pluss::make_note({"4", "8"}))}}),
  });
  std::cout << data.cast().series().registry(0) << "\n";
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
a     | Series | 2      | [1, 2.5]
========================================================================================================================
```
<!-- /example -->

### Example 2

Unreadable text becomes missing; it never raises.

<!-- example: scribble/reference/axel_cast/series_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "pear"}))}}),
  });
  std::cout << data.cast().series().registry(0) << "\n";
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
a     | Series | 2      | [1, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

`invalid` has no effect on numbers: `Raise` still gives a missing value.

<!-- example: scribble/reference/axel_cast/series_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Raise;
  std::cout << data.cast(options).series().registry(0) << "\n";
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
a     | Series | 2      | [1, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

A number type with `series_dtype`.

<!-- example: scribble/reference/axel_cast/series_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"a", Slot(pluss::make_note({"1", "2.5"}))}}),
      Registry({{"a", Slot(pluss::make_note({"4", "8"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.series_dtype = pluss::codem::ScalarType::Float32;
  std::cout << data.cast(options).series().registry(0).dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<float32>
ptype: Note
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_cast/series_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.cast().series().registry(0) << "\n";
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

- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour
- [`duration`](duration.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="note.html">
    <span class="label">Previous</span>
    <span class="title">note</span>
  </a>
  <a class="next-link" href="timeline.html">
    <span class="label">Next</span>
    <span class="title">timeline</span>
  </a>
</div>
