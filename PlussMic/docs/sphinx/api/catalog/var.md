<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ed0bf3e2aa8f -->

# Catalog::var

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::var() const
pluss::kindle::Stream pluss::kindle::Catalog::var(pluss::kindle::Axis axis) const
pluss::kindle::Stream pluss::kindle::Catalog::var(const pluss::kindle::CatalogReduceOptions& options) const
```

## What It Does

Gives the variance of the numbers of each key, or of each entry across keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `axis` | `Axis::Entry` (default) reduces each key; `Axis::Key` reduces across the keys at each entry. |
| `options` | A `CatalogReduceOptions`; its fields are listed on [`Catalog::sum`](sum.md). |

## Returns

A `Stream`: one value for each key with the default axis, one value for each entry with `Axis::Key`.

## Errors

Raises `pluss::Error` when `align` is `Strict` and the keys have different lengths, when `Label` alignment is asked for keys without labels, and when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- The three overloads: default, with an axis, with options
- Every field of the options (see the table), one by one
- Missing values left out and kept
- A key that is not numbers (left out)
- An error and an undefined catalog

### Example 1

The variance of each key: one value for every key.

<!-- example: kindle/reference/catalog/var_1.cpp -->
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
  std::cout << data.var() << "\n";
  return 0;
}
```

Output

```text
 score  1.666666667
visits  166.6666667
ptype: Series
```
<!-- /example -->

### Example 2

Across the keys: one value for every entry.

<!-- example: kindle/reference/catalog/var_2.cpp -->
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
  std::cout << data.var(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
2  338
3  722
ptype: Series
```
<!-- /example -->

### Example 3

A key that is not numbers is left out of the result.

<!-- example: kindle/reference/catalog/var_3.cpp -->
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
  std::cout << data.var() << "\n";
  return 0;
}
```

Output

```text
score  1.666666667
ptype: Series
```
<!-- /example -->

### Example 4

A key that is not numbers is left out across keys too.

<!-- example: kindle/reference/catalog/var_4.cpp -->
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
  std::cout << data.var(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  NaN
3  NaN
ptype: Series
```
<!-- /example -->

### Example 5

A missing value is left out by default.

<!-- example: kindle/reference/catalog/var_5.cpp -->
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
  std::cout << data.var() << "\n";
  return 0;
}
```

Output

```text
 score  1
visits  166.6666667
ptype: Series
```
<!-- /example -->

### Example 6

`unbiased` false divides by n, not n-1.

<!-- example: kindle/reference/catalog/var_6.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.unbiased = false;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
 score  1.25
visits  125
ptype: Series
```
<!-- /example -->

### Example 7

With `skipnull` false, a missing value makes the result missing.

<!-- example: kindle/reference/catalog/var_7.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.skipnull = false;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
 score  NULL
visits  166.6666667
ptype: Series
```
<!-- /example -->

### Example 8

Across keys of different lengths, each entry uses the keys that have it.

<!-- example: kindle/reference/catalog/var_8.cpp -->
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
  std::cout << data.var(pluss::kindle::Axis::Key) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
2  NaN
3  NaN
ptype: Series
```
<!-- /example -->

### Example 9

`Inner` keeps only the entries every key has.

<!-- example: kindle/reference/catalog/var_9.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.align = pluss::kindle::Align::Inner;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
ptype: Series
```
<!-- /example -->

### Example 10

`fill_scalar` pads the shorter key, so every entry has every key.

<!-- example: kindle/reference/catalog/var_10.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.fill_scalar = 0.0;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
2  8
3  2
ptype: Series
```
<!-- /example -->

### Example 11

`Tail` lines the keys up from their last entries.

<!-- example: kindle/reference/catalog/var_11.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.anchor = pluss::kindle::RaggedAnchor::Tail;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  18
3  162
ptype: Series
```
<!-- /example -->

### Example 12

`ended = Null` makes the result missing where a key has run out.

<!-- example: kindle/reference/catalog/var_12.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.ended = pluss::kindle::RaggedEnd::Null;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 13

`min_streams` needs that many keys at an entry.

<!-- example: kindle/reference/catalog/var_13.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.min_streams = 2;
  std::cout << data.var(options) << "\n";
  return 0;
}
```

Output

```text
0  24.5
1  180.5
2  NULL
3  NULL
ptype: Series
```
<!-- /example -->

### Example 14

An error: `Strict` refuses keys of different lengths.

<!-- example: kindle/reference/catalog/var_14.cpp -->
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
  pluss::kindle::CatalogReduceOptions options;
  options.axis = pluss::kindle::Axis::Key;
  options.align = pluss::kindle::Align::Strict;
  try {
    std::cout << data.var(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
var: Catalog reduction: streams must have equal length but 'visits' has 2 records and 'score' has 4
```
<!-- /example -->

### Example 15

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/var_15.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.var() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "var: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
var: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum`](sum.md): a related reduction
- [`mean`](mean.md): a related reduction
- [`min`](min.md): a related reduction

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="update.html">
    <span class="label">Previous</span>
    <span class="title">update</span>
  </a>
  <a class="next-link" href="view.html">
    <span class="label">Next</span>
    <span class="title">view</span>
  </a>
</div>
