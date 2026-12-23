<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b1a2aeba4233 -->

# Slot::info_string

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::string pluss::scribble::Slot::info_string() const
```

## What It Does

Gives the printed summary as text, so that it can be stored or logged.

## Parameters

None.

## Returns

A `std::string`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

A summary of size and type.

<!-- example: scribble/reference/slot/info_string_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.info_string() << "\n";
  return 0;
}
```

Output

```text
Slot Info
  size: 5
  kind: Series
```
<!-- /example -->

### Example 2

Missing values and text.

<!-- example: scribble/reference/slot/info_string_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}));
  std::cout << data.info_string() << "\n";
  const auto words = Slot(pluss::make_note({"a"}));
  std::cout << words.info_string() << "\n";
  return 0;
}
```

Output

```text
Slot Info
  size: 3
  kind: Series
Slot Info
  size: 1
  kind: Note
```
<!-- /example -->

### Example 3

A mixed slot lists how many cells there are of each kind.

<!-- example: scribble/reference/slot/info_string_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot::mix({1.5, "fig"});
  std::cout << data.info_string() << "\n";
  return 0;
}
```

Output

```text
Slot Info
  size: 2
  kind: Mixed
  Note: 1
  Series: 1
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/info_string_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.info_string() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "info_string: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
info_string: Slot::info_string: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`info`](info.md): print it
- [`describe`](describe.md): statistics of the values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="info.html">
    <span class="label">Previous</span>
    <span class="title">info</span>
  </a>
  <a class="next-link" href="interp.html">
    <span class="label">Next</span>
    <span class="title">interp</span>
  </a>
</div>
