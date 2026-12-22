<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Atlas::defined

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
bool pluss::table::Atlas::defined() const noexcept
```

## What It Does

Tells whether the atlas holds a value. A default-constructed `Atlas` holds none, and every other call on it raises. `defined()` is the one question that is safe to ask of it.

## Parameters

None.

## Returns

A `bool`: true when the atlas holds a value (even one with no frames).

## Errors

Does not raise.

## Practical Examples

### Example 1

An atlas built from frames is defined.

<!-- example: table/reference/atlas/defined_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

A default-constructed atlas is not.

<!-- example: table/reference/atlas/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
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

An atlas with no frames is still defined.

<!-- example: table/reference/atlas/defined_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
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

<!-- example: table/reference/atlas/defined_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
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

- [`empty`](empty.md): whether there are no frames
- [`unique`](unique.md): whether the handle is the only one

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="column_names.html">
    <span class="label">Previous</span>
    <span class="title">column_names</span>
  </a>
  <a class="next-link" href="depth.html">
    <span class="label">Next</span>
    <span class="title">depth</span>
  </a>
</div>
