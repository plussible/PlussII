<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3685d9f2e68b -->

# Archive::defined

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
bool pluss::kindle::Archive::defined() const noexcept
```

## What It Does

Tells whether the archive holds a value. A default-constructed `Archive` holds none, and every other call on it raises. `defined()` is the one question that is safe to ask of it.

## Parameters

None.

## Returns

A `bool`: true when the archive holds a value (even one with no catalogs).

## Errors

Does not raise.

## Practical Examples

### Example 1

An archive built from catalogs is defined.

<!-- example: kindle/reference/archive/defined_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

A default-constructed archive is not.

<!-- example: kindle/reference/archive/defined_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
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

An archive with no catalogs is still defined.

<!-- example: kindle/reference/archive/defined_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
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

<!-- example: kindle/reference/archive/defined_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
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

- [`empty`](empty.md): whether there are no catalogs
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
