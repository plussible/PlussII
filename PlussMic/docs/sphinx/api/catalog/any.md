<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09c32c6fd36a -->

# Catalog::any

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::any(bool skipnull = true) const
pluss::kindle::Stream pluss::kindle::Catalog::any(pluss::kindle::Axis axis, bool skipnull = true) const
```

## What It Does

Gives true when at least one value is true or nonzero: for each key, or for each entry across the keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) works on each key; `Axis::Key` across keys. |
| `skipnull` | True (default) leaves missing values out; false makes the result missing wherever a missing value took part. |

## Returns

A `Stream` of true and false.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Without an axis and with one
- skipnull true and false
- A missing value
- An undefined catalog

### Example 1

Whether at least one value is true or nonzero, for each key.

<!-- example: kindle/reference/catalog/any_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 1.0}))},
      {"y", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any() << "\n";
  return 0;
}
```

Output

```text
x  true
y  true
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys, for each entry.

<!-- example: kindle/reference/catalog/any_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 1.0}))},
      {"y", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  true
ptype: Series
```
<!-- /example -->

### Example 3

A missing value is skipped by default.

<!-- example: kindle/reference/catalog/any_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any() << "\n";
  return 0;
}
```

Output

```text
x  true
ptype: Series
```
<!-- /example -->

### Example 4

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/any_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(false) << "\n";
  return 0;
}
```

Output

```text
x  NULL
ptype: Series
```
<!-- /example -->

### Example 5

With an axis and `skipnull` together.

<!-- example: kindle/reference/catalog/any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto data = base.gt(0.5);
  std::cout << data.any(pluss::kindle::Axis::Key, false) << "\n";
  return 0;
}
```

Output

```text
0  true
1  NULL
2  true
ptype: Series
```
<!-- /example -->

### Example 6

An error: the keys must hold true and false.

<!-- example: kindle/reference/catalog/any_6.cpp -->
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
  try {
    std::cout << data.any() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: Catalog::any: feature 'score' must be a Bool Series
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/any_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.any() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`count`](count.md): count the values
- [`all`](all.md): the other

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="all.html">
    <span class="label">Previous</span>
    <span class="title">all</span>
  </a>
  <a class="next-link" href="arrange.html">
    <span class="label">Next</span>
    <span class="title">arrange</span>
  </a>
</div>
