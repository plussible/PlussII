<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Axel::defined

[Back to Axel API Reference](../../axel_api_reference)

## Signature

```cpp
bool pluss::scribble::Axel::defined() const noexcept
```

## What It Does

Tells whether the axel holds a value. A default-constructed `Axel` holds none, and every other call on it raises. `defined()` is the one question that is safe to ask of it.

## Parameters

None.

## Returns

A `bool`: true when the axel holds a value (even one with no registries).

## Errors

Does not raise.

## Practical Examples

### Example 1

An axel built from registries is defined.

<!-- example: scribble/reference/axel/defined_1.cpp -->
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
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A default-constructed axel is not.

<!-- example: scribble/reference/axel/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 3

An axel with no registries is still defined.

<!-- example: scribble/reference/axel/defined_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;
using pluss::scribble::Registry;

int main() {
  const auto data = Axel(std::vector<Registry>{});
  std::cout << std::boolalpha << (data.defined()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

Guarding a call that would raise.

<!-- example: scribble/reference/axel/defined_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Axel;

int main() {
  const Axel data;
  if (data.defined()) {
    std::cout << data.depth() << "\n";
  } else {
    std::cout << "no value\n";
  }
  return 0;
}
```

Output

```text
no value
```
<!-- /example -->

## See Also

- [`empty`](empty.md): whether there are no registries
- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count_kinds.html">
    <span class="label">Previous</span>
    <span class="title">count_kinds</span>
  </a>
  <a class="next-link" href="depth.html">
    <span class="label">Next</span>
    <span class="title">depth</span>
  </a>
</div>
