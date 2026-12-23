<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: faba1691e97f -->

# Catalog::prod

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::prod(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, bool skipnull = true) const
```

## What It Does

Multiplies the numbers of each key, or of each entry across keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) reduces each key; `Axis::Key` reduces across the keys at each entry. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |

## Returns

A `Stream`: one value for each key with the default axis, one value for each entry with `Axis::Key`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The product of each key.

<!-- example: kindle/reference/catalog/prod_1.cpp -->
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
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
 score  24
visits  240000
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys: one value for every entry.

<!-- example: kindle/reference/catalog/prod_2.cpp -->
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
  std::cout << data.prod(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  30
1  20
2  120
3  80
ptype: Series
```
<!-- /example -->

### Example 3

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/prod_3.cpp -->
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
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
score  24
ptype: Series
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: kindle/reference/catalog/prod_4.cpp -->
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
  std::cout << data.prod() << "\n";
  return 0;
}
```

Output

```text
 score  24
visits  240000
ptype: Series
```
<!-- /example -->

### Example 5

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/prod_5.cpp -->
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
  std::cout << data.prod(pluss::kindle::Axis::Entry, false) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  240000
ptype: Series
```
<!-- /example -->

### Example 6

Across keys of different lengths, each entry uses the keys that have it.

<!-- example: kindle/reference/catalog/prod_6.cpp -->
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
  std::cout << data.prod(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  30
1  20
2  4
3  2
ptype: Series
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/prod_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.prod() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "prod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
prod: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): a related reduction
- [`mean`](mean.md): a related reduction
- [`median`](median.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pow.html">
    <span class="label">Previous</span>
    <span class="title">pow</span>
  </a>
  <a class="next-link" href="ptypes.html">
    <span class="label">Next</span>
    <span class="title">ptypes</span>
  </a>
</div>
