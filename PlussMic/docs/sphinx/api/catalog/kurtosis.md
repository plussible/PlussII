<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: dac2f06ca32a -->

# Catalog::kurtosis

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::kurtosis(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, std::int64_t min_count = 4) const
```

## What It Does

Gives the excess kurtosis: how heavy the tails are, for each key or across the keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) works on each key; `Axis::Key` across keys. |
| `min_count` | How many values a result needs; fewer gives a missing value. Default 4. |

## Returns

A `Stream`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The kurtosis of each key.

<!-- example: kindle/reference/catalog/kurtosis_1.cpp -->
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
  std::cout << data.kurtosis() << "\n";
  return 0;
}
```

Output

```text
 score  4.272146532
visits  -1.2
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys needs enough keys at each entry.

<!-- example: kindle/reference/catalog/kurtosis_2.cpp -->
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
  std::cout << data.kurtosis(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  3.76434949
1  -0.612244898
2  0.1298701299
3  -2.812219872
ptype: Series
```
<!-- /example -->

### Example 3

`min_count` is how many values a result needs; the default is 4.

<!-- example: kindle/reference/catalog/kurtosis_3.cpp -->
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
  std::cout << data.kurtosis(pluss::kindle::Axis::Entry, 5) << "\n";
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

<!-- example: kindle/reference/catalog/kurtosis_4.cpp -->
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
  std::cout << data.kurtosis() << "\n";
  return 0;
}
```

Output

```text
x  4.272146532
ptype: Series
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/kurtosis_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.kurtosis() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): spread
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="labels.html">
    <span class="label">Next</span>
    <span class="title">labels</span>
  </a>
</div>
