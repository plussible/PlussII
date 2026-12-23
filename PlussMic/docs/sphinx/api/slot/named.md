<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7ef0600c2f1e -->

# Slot::named

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
bool pluss::scribble::Slot::named() const
```

## What It Does

Whether the slot carries a name.

## Parameters

None.

## Returns

A `bool`.

## Errors

Raises `pluss::Error` when the slot was declared without a value.

## Practical Examples

### Example 1

A new value has none.

<!-- example: scribble/reference/slot/named_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.named() << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

After naming it does.

<!-- example: scribble/reference/slot/named_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << std::boolalpha << data.name("price").named() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

Check before reading the name.

<!-- example: scribble/reference/slot/named_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  if (price.named()) std::cout << price.name() << "\n";
  return 0;
}
```

Output

```text
price
```
<!-- /example -->

### Example 4

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/named_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << std::boolalpha << data.named() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "named: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
named: Slot::named: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`name`](name.md): read or set it
- [`unname`](unname.md): remove it

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="name.html">
    <span class="label">Previous</span>
    <span class="title">name</span>
  </a>
  <a class="next-link" href="ncases.html">
    <span class="label">Next</span>
    <span class="title">ncases</span>
  </a>
</div>
