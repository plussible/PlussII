<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 29b4f86b13a6 -->

# Catalog::se

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::se(pluss::kindle::Axis axis = pluss::kindle::Axis::Entry, pluss::table::ErrorTarget target = pluss::table::ErrorTarget::Mean, const pluss::table::StatisticOptions& options = {}) const
```

## What It Does

Gives the standard error of each key, or of each entry across the keys: how far the mean or the median is likely to sit from the true value.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) works on each key; `Axis::Key` across keys. |
| `target` | `Mean` (default) gives the error of the mean. `Median` is accepted by the call but refused with an error: only the mean is available. |
| `options` | `ddof` (default 1) is subtracted from the count in the divisor; `min_count` (default 1) is how many values a result needs, else it is missing. |

## Returns

A `Stream`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Both axes
- The default target and the refused one
- ddof and min_count
- A key that is not numbers
- An undefined catalog

### Example 1

The standard error of the mean of each key.

<!-- example: kindle/reference/catalog/se_1.cpp -->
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
  std::cout << data.se() << "\n";
  return 0;
}
```

Output

```text
 score  0.6454972244
visits  6.454972244
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys.

<!-- example: kindle/reference/catalog/se_2.cpp -->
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
  std::cout << data.se(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  3.5
1  9.5
2  13
3  19
ptype: Series
```
<!-- /example -->

### Example 3

An error: only the standard error of the mean is available; the median target is refused, as it is for `DataFrame`.

<!-- example: kindle/reference/catalog/se_3.cpp -->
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
    std::cout << data.se(pluss::kindle::Axis::Entry, pluss::table::ErrorTarget::Median) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: Catalog::se: only ErrorTarget::Mean is currently supported
```
<!-- /example -->

### Example 4

`ddof` 0 divides by n instead of n-1.

<!-- example: kindle/reference/catalog/se_4.cpp -->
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
  pluss::table::StatisticOptions options;
  options.ddof = 0;
  std::cout << data.se(pluss::kindle::Axis::Entry, pluss::table::ErrorTarget::Mean, options) << "\n";
  return 0;
}
```

Output

```text
 score  0.5590169944
visits  5.590169944
ptype: Series
```
<!-- /example -->

### Example 5

`min_count` is how many values a result needs; with more than the key holds, the result is missing.

<!-- example: kindle/reference/catalog/se_5.cpp -->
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
  pluss::table::StatisticOptions options;
  options.min_count = 5;
  std::cout << data.se(pluss::kindle::Axis::Entry, pluss::table::ErrorTarget::Mean, options) << "\n";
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

### Example 6

A key that is not numbers is left out.

<!-- example: kindle/reference/catalog/se_6.cpp -->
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
  std::cout << data.se() << "\n";
  return 0;
}
```

Output

```text
score  0.6454972244
ptype: Series
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/se_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.se() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "se: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
se: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`std`](std.md): standard deviation
- [`mean`](mean.md): the average

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="scribbelize.html">
    <span class="label">Previous</span>
    <span class="title">scribbelize</span>
  </a>
  <a class="next-link" href="search.html">
    <span class="label">Next</span>
    <span class="title">search</span>
  </a>
</div>
