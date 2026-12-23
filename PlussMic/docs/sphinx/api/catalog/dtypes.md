<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7edbd09bf189 -->

# Catalog::dtypes

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::dtypes() const
```

## What It Does

Gives the kind and element type of each key, as text, labelled by the key.

## Parameters

None.

## Returns

A `Stream` of text, one entry per key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The element type of every key.

<!-- example: kindle/reference/catalog/dtypes_1.cpp -->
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
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
 score  Series<float64>
visits  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 2

Different kinds of key.

<!-- example: kindle/reference/catalog/dtypes_2.cpp -->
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
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
city  Note<utf8>
   n  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/dtypes_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.dtypes() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "dtypes: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dtypes: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ptypes`](ptypes.md): the kind only
- [`astype`](astype.md): change the types

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>
