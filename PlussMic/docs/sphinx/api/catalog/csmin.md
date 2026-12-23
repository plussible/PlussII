<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5972a75dc5d7 -->

# Catalog::csmin

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::csmin(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool skipnull = true) const
```

## What It Does

Finds where the smallest value is: its position in each key, or with `Axis::Key` the name of the key that holds the smallest value at each entry. Use `min` for the value itself.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) gives the position of the value in each key; `Axis::Key` gives, for each entry, the name of the key that holds it. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing for a key that has one. |

## Returns

A `Stream`: positions with the default axis (numbers), key names with `Axis::Key` (text).

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The position of the smallest value in each key.

<!-- example: kindle/reference/catalog/csmin_1.cpp -->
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
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
 score  1
visits  0
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys: the name of the key that holds the smallest value at each entry.

<!-- example: kindle/reference/catalog/csmin_2.cpp -->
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
  std::cout << data.csmin(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  score
1  score
2  score
3  score
ptype: Note
```
<!-- /example -->

### Example 3

With equal values, the first position is given.

<!-- example: kindle/reference/catalog/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({4.0, 1.0, 4.0, 1.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
 score  1
visits  0
ptype: Series
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: kindle/reference/catalog/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
 score  3
visits  0
ptype: Series
```
<!-- /example -->

### Example 5

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/csmin_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmin(pluss::kindle::Axis::Entry, false) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  0
ptype: Series
```
<!-- /example -->

### Example 6

Across keys of different lengths, each entry uses the keys that have it.

<!-- example: kindle/reference/catalog/csmin_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.csmin(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  score
1  score
2  score
3  score
ptype: Note
```
<!-- /example -->

### Example 7

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/csmin_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.csmin() << "\n";
  return 0;
}
```

Output

```text
score  1
ptype: Series
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/csmin_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.csmin() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`csmax`](csmax.md): the other end
- [`min`](min.md): the value itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>
