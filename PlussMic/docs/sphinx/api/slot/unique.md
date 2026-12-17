<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Slot::unique

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
bool pluss::scribble::Slot::unique() const noexcept
```

## What It Does

Whether this handle is the only one that refers to the data. It is about sharing between handles, not about repeated values: for those use `distinct` or `duplicated`.

## Parameters

None.

## Returns

A `bool`.

## Errors

Raises nothing. A slot declared without a value gives `false`.

## Practical Examples

### Example 1

A new value is held by one handle.

<!-- example: scribble/reference/slot/unique_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy of the handle shares the data, so neither is the only one.

<!-- example: scribble/reference/slot/unique_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const Slot second = data;
  std::cout << std::boolalpha << data.unique() << " " << second.unique() << "\n";
  return 0;
}
```

Output

```text
false false
```
<!-- /example -->

### Example 3

Repeated values do not matter here; `ndistinct` answers that question.

<!-- example: scribble/reference/slot/unique_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({1.0, 1.0}));
  std::cout << std::boolalpha << data.unique() << " " << data.ndistinct().to_int() << "\n";
  return 0;
}
```

Output

```text
true 1
```
<!-- /example -->

### Example 4

A value declared without data is not unique, and asking does not raise.

<!-- example: scribble/reference/slot/unique_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  std::cout << std::boolalpha << data.unique() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

## See Also

- [`distinct`](distinct.md): each different value
- [`duplicated`](duplicated.md): which positions repeat
- [`ndistinct`](ndistinct.md): how many different values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="type_counts.html">
    <span class="label">Previous</span>
    <span class="title">type_counts</span>
  </a>
  <a class="next-link" href="unname.html">
    <span class="label">Next</span>
    <span class="title">unname</span>
  </a>
</div>
