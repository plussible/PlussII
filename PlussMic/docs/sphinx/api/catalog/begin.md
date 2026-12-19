<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a0d3777268d8 -->

# Catalog::begin

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
const_iterator pluss::kindle::Catalog::begin() const
```

## What It Does

Starts a walk over the key names, so a catalog can be used in a range `for`. Together with `end` it visits each key name once, in order.

## Parameters

None.

## Returns

A constant iterator over the names.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Walk the key names.

<!-- example: kindle/reference/catalog/begin_1.cpp -->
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
  for (const auto& name : data) std::cout << name << "\n";
  return 0;
}
```

Output

```text
score
visits
```
<!-- /example -->

### Example 2

Use the names to read each stream.

<!-- example: kindle/reference/catalog/begin_2.cpp -->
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
  for (const auto& name : data) std::cout << name << " " << data.keys(name).size() << "\n";
  return 0;
}
```

Output

```text
score 4
visits 4
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/begin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    for (const auto& name : data) std::cout << name << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "begin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
begin: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`end`](end.md): the end of the walk
- [`keys`](keys.md): read the names as a list

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="audit_keys.html">
    <span class="label">Previous</span>
    <span class="title">audit_keys</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>
