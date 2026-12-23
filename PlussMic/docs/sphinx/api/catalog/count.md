<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: df3da7ee6342 -->

# Catalog::count

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::count(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry) const
```

## What It Does

Counts the values that are present: in each key, or in each entry across the keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) counts each key; `Axis::Key` counts, at each entry, the keys that have a value there. |

## Returns

A `Stream` of counts.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The number of values in each key.

<!-- example: kindle/reference/catalog/count_1.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
 score  4
visits  4
ptype: Series
```
<!-- /example -->

### Example 2

Across keys: how many keys have a value at each entry.

<!-- example: kindle/reference/catalog/count_2.cpp -->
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
  std::cout << data.count(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  2
1  2
2  1
3  1
ptype: Series
```
<!-- /example -->

### Example 3

Missing values are not counted.

<!-- example: kindle/reference/catalog/count_3.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
 score  3
visits  4
ptype: Series
```
<!-- /example -->

### Example 4

A key that is not numbers is counted too.

<!-- example: kindle/reference/catalog/count_4.cpp -->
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
  std::cout << data.count() << "\n";
  return 0;
}
```

Output

```text
 city  4
score  4
ptype: Series
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/count_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "count: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
count: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): add them up
- [`mean`](mean.md): their average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr_with.html">
    <span class="label">Previous</span>
    <span class="title">corr_with</span>
  </a>
  <a class="next-link" href="count_kinds.html">
    <span class="label">Next</span>
    <span class="title">count_kinds</span>
  </a>
</div>
