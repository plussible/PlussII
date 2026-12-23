<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c1e7dfed6b97 -->

# Slot::name

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
std::string pluss::scribble::Slot::name() const
pluss::scribble::Slot pluss::scribble::Slot::name(std::string value) const
```

## What It Does

Without an argument it gives the name of the slot; with one it gives a copy carrying that name. The name travels with the data into printed output and tables.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | The new name. It must not be empty. |

## Returns

A `std::string`, or a new `Slot` when a name is given.

## Errors

Raises `pluss::Error` when no name is set and none is given, when the new name is empty, and when the slot was declared without a value.

## Practical Examples

### Example 1

Give a name and read it back.

<!-- example: scribble/reference/slot/name_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  std::cout << price.name() << "\n";
  return 0;
}
```

Output

```text
price
```
<!-- /example -->

### Example 2

The original keeps no name.

<!-- example: scribble/reference/slot/name_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  const auto price = data.name("price");
  std::cout << std::boolalpha << data.named() << " " << price.named() << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 3

The name shows in the printed value.

<!-- example: scribble/reference/slot/name_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.name("price").head(2) << "\n";
  return 0;
}
```

Output

```text
0  3
1  1
Name: price, ptype: Series
```
<!-- /example -->

### Example 4

An error: reading a name that was never set.

<!-- example: scribble/reference/slot/name_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.name() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "name: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
name: Slot::name: name is not set
```
<!-- /example -->

### Example 5

An error: a name cannot be empty.

<!-- example: scribble/reference/slot/name_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  try {
    std::cout << data.name("") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "name: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
name: Slot::name(value): name must not be empty
```
<!-- /example -->

## See Also

- [`named`](named.md): whether a name is set
- [`unname`](unname.md): remove the name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mul.html">
    <span class="label">Previous</span>
    <span class="title">mul</span>
  </a>
  <a class="next-link" href="named.html">
    <span class="label">Next</span>
    <span class="title">named</span>
  </a>
</div>
