<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 306f510a700a -->

# Catalog::labels

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogLabelAccessor pluss::kindle::Catalog::labels() const
```

## What It Does

Starts work on the labels of the entries: reading them, setting them from a list or from keys, turning them back into a key, sorting, aligning and handling named levels. The accessor's methods are used in the examples below and in `unstack` and `align`.

## Parameters

None.

## Returns

A `CatalogLabelAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The labels of the entries, and whether there are any.

<!-- example: kindle/reference/catalog/labels_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().values() << "\n" << data.labels().has() << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note

1
```
<!-- /example -->

### Example 2

Set labels from a list of text.

<!-- example: kindle/reference/catalog/labels_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"x", "y", "z"}));
  std::cout << data.labels().values() << "\n";
  return 0;
}
```

Output

```text
0  x
1  y
2  z
ptype: Note
```
<!-- /example -->

### Example 3

Turn a key into the labels.

<!-- example: kindle/reference/catalog/labels_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({
      {"name", Stream(pluss::make_note({"a", "b"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto data = flat.labels().set("name");
  std::cout << data << "\n" << data.labels().values() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================

0  a
1  b
ptype: Note
```
<!-- /example -->

### Example 4

Turn the labels back into a key.

<!-- example: kindle/reference/catalog/labels_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().reset("name") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [v, name]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
name                     | Note         | Note             | 3       | [a, b, c]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

Sort by label, descending.

<!-- example: kindle/reference/catalog/labels_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().sort(false).labels().values() << "\n";
  return 0;
}
```

Output

```text
0  c
1  b
2  a
ptype: Note
```
<!-- /example -->

### Example 6

Check the order of the labels.

<!-- example: kindle/reference/catalog/labels_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().monotonic() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 7

Align the entries to new labels.

<!-- example: kindle/reference/catalog/labels_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto flat = Catalog({{"v", Stream(pluss::make_series({1.0, 2.0, 3.0}))}});
  const auto data = flat.labels().set(pluss::make_note({"a", "b", "c"}));
  std::cout << data.labels().align(Stream(pluss::make_note({"c", "a", "z"}))) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [v]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 3       | [3, 1, NULL]                                     
========================================================================================================================
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/labels_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.labels().values() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "labels: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
labels: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`align`](align.md): align to new labels
- [`search`](search.md): choose entries by label
- [`unstack`](unstack.md): spread a level into keys

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kurtosis.html">
    <span class="label">Previous</span>
    <span class="title">kurtosis</span>
  </a>
  <a class="next-link" href="land.html">
    <span class="label">Next</span>
    <span class="title">land</span>
  </a>
</div>
