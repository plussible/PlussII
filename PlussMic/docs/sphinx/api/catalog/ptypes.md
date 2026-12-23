<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d119efe753bf -->

# Catalog::ptypes

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::ptypes() const
```

## What It Does

Gives the kind of each key (`Series`, `Note`, ...), as text, labelled by the key.

## Parameters

None.

## Returns

A `Stream` of text, one entry per key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The kind of each key.

<!-- example: kindle/reference/catalog/ptypes_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.ptypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series
visits  Series
ptype: Note
```
<!-- /example -->

### Example 2

Different kinds of key.

<!-- example: kindle/reference/catalog/ptypes_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b"}))},
      {"n", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.ptypes() << "\n";
  return 0;
}
```

Output

```text
city  Note
   n  Series
ptype: Note
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ptypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ptypes() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ptypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ptypes: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`dtypes`](dtypes.md): kind and element type

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="prod.html">
    <span class="label">Previous</span>
    <span class="title">prod</span>
  </a>
  <a class="next-link" href="put.html">
    <span class="label">Next</span>
    <span class="title">put</span>
  </a>
</div>
