<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ac2a401413ea -->

# AxelCastAccessor::duration

[Back to AxelCastAccessor API Reference](../../axel_cast_accessor_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::scribble::AxelCastAccessor::duration() const
```

## What It Does

Reads the values of every track as lengths of time. Numbers and text are both read as whole nanoseconds, so no unit is guessed; the options say what to do with a value that cannot be read.

## Parameters

None.

## Returns

An `Axel` of duration tracks.

## Errors

Raises `pluss::Error` when a value cannot be read and `invalid` is `Raise`, and when the axel was declared without a value.

## Practical Examples

### Example 1

Whole numbers as nanoseconds.

<!-- example: scribble/reference/axel_cast/duration_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_series(std::vector<std::int64_t>{1000000000, 5}))}}),
  });
  std::cout << data.cast().duration().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
ns    | Duration | 2      | [PT1S, PT0.000000005S]
========================================================================================================================
```
<!-- /example -->

### Example 2

Text holding whole nanoseconds.

<!-- example: scribble/reference/axel_cast/duration_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_note({"1000000000", "-5"}))}}),
  });
  std::cout << data.cast().duration().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
ns    | Duration | 2      | [PT1S, -PT0.000000005S]
========================================================================================================================
```
<!-- /example -->

### Example 3

Unreadable text becomes missing with `invalid = Null`.

<!-- example: scribble/reference/axel_cast/duration_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_note({"1500", "pear"}))}}),
  });
  pluss::table::ShelfCastOptions options;
  options.invalid = pluss::table::ParseInvalid::Null;
  std::cout << data.cast(options).duration().registry(0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=1
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype    | states | preview
------------------------------------------------------------------------------------------------------------------------
ns    | Duration | 2      | [PT0.0000015S, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: unreadable text with the default `Raise`.

<!-- example: scribble/reference/axel_cast/duration_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Axel({
      Registry({{"ns", Slot(pluss::make_note({"pear"}))}}),
  });
  try {
    std::cout << data.cast().duration().registry(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duration: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duration: Axel::cast(Duration): could not parse exact signed nanoseconds from 'pear'
```
<!-- /example -->

### Example 5

An error: an axel declared without a value cannot be used.

<!-- example: scribble/reference/axel_cast/duration_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  try {
    std::cout << data.cast().duration().registry(0) << "\n";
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

- [`series`](series.md): a neighbour
- [`note`](note.md): a neighbour
- [`timeline`](timeline.md): a neighbour

<div class="pluss-inline-prev-next">
  <a class="next-link" href="note.html">
    <span class="label">Next</span>
    <span class="title">note</span>
  </a>
</div>
