<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 31a77721e06b -->

# Catalog::copy

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::copy() const
```

## What It Does

Makes a separate copy with its own storage. Plain assignment shares storage until one handle is edited; `copy` does not.

## Parameters

None.

## Returns

A new `Catalog` with the same contents.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A copy is independent of the original.

<!-- example: kindle/reference/catalog/copy_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  auto copy = data.copy();
  copy.rename_("score", "points");
  std::cout << data.keys()[0] << " " << copy.keys()[0] << "\n";
  return 0;
}
```

Output

```text
score points
```
<!-- /example -->

### Example 2

The copy holds the same contents.

<!-- example: kindle/reference/catalog/copy_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << data.equals(data.copy()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

The copy does not share storage.

<!-- example: kindle/reference/catalog/copy_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << data.copy().unique() << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/copy_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    const auto copy = data.copy();
  } catch (const pluss::Error& e) {
    std::cout << "copy: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
copy: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`unique`](unique.md): whether storage is shared
- [`equals`](equals.md): compare contents

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contingency.html">
    <span class="label">Previous</span>
    <span class="title">contingency</span>
  </a>
  <a class="next-link" href="corr.html">
    <span class="label">Next</span>
    <span class="title">corr</span>
  </a>
</div>
