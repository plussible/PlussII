<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5763ef679bc0 -->

# Catalog::interp

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::interp(pluss::msharp::RangeView::Of<std::string_view> keys = {}, std::int64_t limit = -1) const
```

## What It Does

Fills missing numbers by drawing a straight line between the present values on each side of a gap.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to fill; without them every key. |
| `limit` | The most missing values to fill in one gap; -1 (default) fills them all. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Fill missing values on a straight line between the present neighbours.

<!-- example: kindle/reference/catalog/interp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.interp() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

`limit` fills at most that many in a row.

<!-- example: kindle/reference/catalog/interp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  std::cout << data.interp({}, 1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 4       | [1, 2, NULL, 4]                                  
========================================================================================================================
```
<!-- /example -->

### Example 3

Only some keys.

<!-- example: kindle/reference/catalog/interp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
      {"y", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  const std::vector<std::string_view> chosen = {"x"};
  std::cout << data.interp(chosen) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, y]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
y                        | Series       | Series[float64]  | 4       | [1, NULL, NULL, 4]                               
========================================================================================================================
```
<!-- /example -->

### Example 4

A gap at the start or end has no neighbour on one side and stays missing.

<!-- example: kindle/reference/catalog/interp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({9.0, 2.0, 9.0, 4.0, 9.0}), pluss::make_series({false, true, false, true, false}))},
  });
  std::cout << data.interp() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 5       | [NULL, 2, 3, ..., NULL]                          
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a named key must exist.

<!-- example: kindle/reference/catalog/interp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 9.0, 4.0}), pluss::make_series({true, false, false, true}))},
  });
  try {
    const std::vector<std::string_view> chosen = {"height"};
    std::cout << data.interp(chosen) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Catalog::interp: unknown key 'height'
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/interp_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.interp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "interp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
interp: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ffill`](ffill.md): carry the last value forward
- [`fillnull`](fillnull.md): fill with one value

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="insert.html">
    <span class="label">Previous</span>
    <span class="title">insert</span>
  </a>
  <a class="next-link" href="invalid.html">
    <span class="label">Next</span>
    <span class="title">invalid</span>
  </a>
</div>
