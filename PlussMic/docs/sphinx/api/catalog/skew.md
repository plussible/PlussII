<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4f81728d7785 -->

# Catalog::skew

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::skew(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, std::int64_t min_count = 3) const
```

## What It Does

Gives the skewness: how lopsided the values are, for each key or across the keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) works on each key; `Axis::Key` across keys. |
| `min_count` | How many values a result needs; fewer gives a missing value. Default 3. |

## Returns

A `Stream`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The skew of each key.

<!-- example: kindle/reference/catalog/skew_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({1.0, 2.0, 3.0, 10.0, 2.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}))},
  });
  std::cout << data.skew() << "\n";
  return 0;
}
```

Output

```text
 score  2.028699102
visits  0
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys needs enough keys at each entry.

<!-- example: kindle/reference/catalog/skew_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0, 10.0}))},
      {"b", Stream(pluss::make_series({2.0, 2.0, 5.0, 1.0}))},
      {"c", Stream(pluss::make_series({9.0, 1.0, 1.0, 4.0}))},
      {"d", Stream(pluss::make_series({3.0, 3.0, 8.0, 2.0}))},
      {"e", Stream(pluss::make_series({1.0, 1.0, 2.0, 9.0}))},
  });
  std::cout << data.skew(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  1.912899359
1  0.5122408326
2  0.9266785331
3  0.3472750954
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many values a result needs; the default is 3.

<!-- example: kindle/reference/catalog/skew_3.cpp -->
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
  std::cout << data.skew(pluss::kindle::Axis::Entry, 5) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  NULL
ptype: Series
```
<!-- /example -->

### Example 4

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/skew_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"a", "b", "c", "d", "e"}))},
      {"x", Stream(pluss::make_series({1.0, 2.0, 3.0, 10.0, 2.0}))},
  });
  std::cout << data.skew() << "\n";
  return 0;
}
```

Output

```text
x  2.028699102
ptype: Series
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/skew_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.skew() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "skew: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
skew: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): spread
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="similarity.html">
    <span class="label">Previous</span>
    <span class="title">similarity</span>
  </a>
  <a class="next-link" href="slice.html">
    <span class="label">Next</span>
    <span class="title">slice</span>
  </a>
</div>
