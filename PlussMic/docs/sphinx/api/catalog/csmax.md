<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4e4ac1c817fb -->

# Catalog::csmax

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::csmax(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool skipnull = true) const
```

## What It Does

Finds where the largest value is: its position in each key, or with `Axis::Key` the name of the key that holds the largest value at each entry. Use `max` for the value itself.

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

The position of the largest value in each key.

<!-- example: kindle/reference/catalog/csmax_1.cpp -->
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
  std::cout << data.csmax() << "\n";
  return 0;
}
```

Output

```text
 score  2
visits  3
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys: the name of the key that holds the largest value at each entry.

<!-- example: kindle/reference/catalog/csmax_2.cpp -->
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
  std::cout << data.csmax(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  visits
1  visits
2  visits
3  visits
ptype: Note
```
<!-- /example -->

### Example 3

With equal values, the first position is given.

<!-- example: kindle/reference/catalog/csmax_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({4.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.csmax() << "\n";
  return 0;
}
```

Output

```text
 score  0
visits  3
ptype: Series
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: kindle/reference/catalog/csmax_4.cpp -->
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
  std::cout << data.csmax() << "\n";
  return 0;
}
```

Output

```text
 score  2
visits  3
ptype: Series
```
<!-- /example -->

### Example 5

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/csmax_5.cpp -->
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
  std::cout << data.csmax(pluss::kindle::Axis::Entry, false) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  3
ptype: Series
```
<!-- /example -->

### Example 6

Across keys of different lengths, each entry uses the keys that have it.

<!-- example: kindle/reference/catalog/csmax_6.cpp -->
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
  std::cout << data.csmax(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  visits
1  visits
2  score
3  score
ptype: Note
```
<!-- /example -->

### Example 7

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/csmax_7.cpp -->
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
  std::cout << data.csmax() << "\n";
  return 0;
}
```

Output

```text
score  2
ptype: Series
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/csmax_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.csmax() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "csmax: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmax: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`csmin`](csmin.md): the other end
- [`max`](max.md): the value itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="covar.html">
    <span class="label">Previous</span>
    <span class="title">covar</span>
  </a>
  <a class="next-link" href="csmin.html">
    <span class="label">Next</span>
    <span class="title">csmin</span>
  </a>
</div>
