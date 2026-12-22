<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8706286a5397 -->

# Archive::std_depth

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Archive::std_depth(const pluss::kindle::ArchiveDepthReduceOptions& options = {}) const
```

## What It Does

Gives the standard deviation, key by key, of the records of every catalog. A position held by one catalog only has no deviation and is missing.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | An `ArchiveDepthReduceOptions`; its fields are listed below. |

### ArchiveDepthReduceOptions fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `keys` | `Align` | `Outer` | Which keys the result has. `Outer` keeps every key seen at any depth; `Inner` keeps the keys present at every depth; `Left` uses the first catalog's keys and `Right` the last one's; `Strict` requires the same keys in the same order at every depth. |
| `matching` | `ArchiveDepthMatching` | `Auto` | How records at different depths are said to be the same observation. `Position` matches by place, `Label` by record label, `Auto` uses labels when every catalog has them for the key and positions when none does. |
| `entries` | `CatalogReduceOptions` | `axis = Axis::Key` | The reduction applied to the observations of one key across depth: `skipnull`, `unbiased` and the ragged settings as for [`Catalog::sum`](../catalog/sum.md). Its `axis` must stay `Axis::Key`. |

## Returns

A `Catalog`: one key for each key kept by `options.keys`, holding the reduction across depth of that key's records.

## Errors

Raises `pluss::Error` when the archive has no catalogs, when `keys` is `Strict` and the catalogs' keys differ, when `matching` is `Label` and a key is not labelled at every depth, when `matching` is `Auto` and only some depths label a key, when `entries.axis` is not `Axis::Key`, and when the archive was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Default options
- Every `Align` value (Outer, Inner, Left, Right, Strict)
- Both `ArchiveDepthMatching` values besides Auto (Position, Label)
- Ragged dates
- Missing values with `skipnull` true and false
- Errors: strict keys, label matching, no catalogs, undefined archive
- `unbiased`

### Example 1

The standard deviation across the two dates, record by record.

<!-- example: kindle/reference/archive/std_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [0.707106781187, 4.24264068712, 2.12132034356]   
visits                   | Series       | Series[float64]  | 3       | [21.2132034356, 21.2132034356, 21.2132034356]    
========================================================================================================================
```
<!-- /example -->

### Example 2

Dates of different lengths: each position uses the dates that have it.

<!-- example: kindle/reference/archive/std_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}, {"qty", Stream(pluss::make_series({1.0, 1.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0, 5.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0, 2.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [price, qty]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 3       | [1.41421356237, 1.41421356237, NaN]              
qty                      | Series       | Series[float64]  | 3       | [0.707106781187, 0.707106781187, NaN]            
========================================================================================================================
```
<!-- /example -->

### Example 3

A key found at one depth only is kept by default (`Align::Outer`).

<!-- example: kindle/reference/archive/std_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [price, qty]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 2       | [1.41421356237, 1.41421356237]                   
qty                      | Series       | Series[float64]  | 2       | [NaN, NaN]                                       
========================================================================================================================
```
<!-- /example -->

### Example 4

`Align::Inner` keeps only the keys every date has.

<!-- example: kindle/reference/archive/std_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.keys = pluss::kindle::Align::Inner;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 2       | [1.41421356237, 1.41421356237]                   
========================================================================================================================
```
<!-- /example -->

### Example 5

`Align::Left` takes the keys of the first date, `Align::Right` those of the last.

<!-- example: kindle/reference/archive/std_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.keys = pluss::kindle::Align::Left;
  std::cout << data.std_depth(options) << "\n";
  options.keys = pluss::kindle::Align::Right;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 2       | [1.41421356237, 1.41421356237]                   
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [price, qty]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 2       | [1.41421356237, 1.41421356237]                   
qty                      | Series       | Series[float64]  | 2       | [NaN, NaN]                                       
========================================================================================================================
```
<!-- /example -->

### Example 6

`Align::Strict` refuses dates whose keys differ.

<!-- example: kindle/reference/archive/std_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}))}}),
      Catalog({{"price", Stream(pluss::make_series({3.0, 4.0}))}, {"qty", Stream(pluss::make_series({2.0, 2.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.keys = pluss::kindle::Align::Strict;
  try {
    std::cout << data.std_depth(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Archive depth reduction: strict key alignment requires identical key names and order
```
<!-- /example -->

### Example 7

`ArchiveDepthMatching::Position` matches records by place.

<!-- example: kindle/reference/archive/std_depth_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.matching = pluss::kindle::ArchiveDepthMatching::Position;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [0.707106781187, 4.24264068712, 2.12132034356]   
visits                   | Series       | Series[float64]  | 3       | [21.2132034356, 21.2132034356, 21.2132034356]    
========================================================================================================================
```
<!-- /example -->

### Example 8

`ArchiveDepthMatching::Label` matches records by their labels, so records line up even when the order differs.

<!-- example: kindle/reference/archive/std_depth_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"x", "y"})))}}),
      Catalog({{"price", Stream(pluss::make_series({20.0, 10.0}), std::nullopt, pluss::table::Shelf(pluss::make_note({"y", "x"})))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.matching = pluss::kindle::ArchiveDepthMatching::Label;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 2       | [6.36396103068, 12.7279220614]                   
========================================================================================================================
```
<!-- /example -->

### Example 9

An error: label matching needs labels on every date.

<!-- example: kindle/reference/archive/std_depth_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.matching = pluss::kindle::ArchiveDepthMatching::Label;
  try {
    std::cout << data.std_depth(options) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Archive depth reduction: label matching requires labels on every participating slice
```
<!-- /example -->

### Example 10

A missing value is left out by default; with `entries.skipnull` false it makes the result missing.

<!-- example: kindle/reference/archive/std_depth_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"price", Stream(pluss::make_series({1.0, 2.0, 3.0}), pluss::make_series({true, false, true}))}}),
      Catalog({{"price", Stream(pluss::make_series({4.0, 5.0, 6.0}))}}),
  });
  std::cout << data.std_depth() << "\n";
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.entries.skipnull = false;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 3       | [2.12132034356, NaN, 2.12132034356]              
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=1
keys: [price]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
price                    | Series       | Series[float64]  | 3       | [2.12132034356, NULL, 2.12132034356]             
========================================================================================================================
```
<!-- /example -->

### Example 11

`entries.unbiased` false divides by n, not n-1.

<!-- example: kindle/reference/archive/std_depth_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  pluss::kindle::ArchiveDepthReduceOptions options;
  options.entries.unbiased = false;
  std::cout << data.std_depth(options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 3       | [0.5, 3, 1.5]                                    
visits                   | Series       | Series[float64]  | 3       | [15, 15, 15]                                     
========================================================================================================================
```
<!-- /example -->

### Example 12

An error: an archive with no catalogs.

<!-- example: kindle/reference/archive/std_depth_12.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
  try {
    std::cout << data.std_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Archive depth reduction requires at least one catalog
```
<!-- /example -->

### Example 13

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/std_depth_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << data.std_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "std_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
std_depth: Archive depth reduction: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sum_depth`](sum_depth.md): another reduction across depth
- [`mean_depth`](mean_depth.md): another reduction across depth
- [`min_depth`](min_depth.md): another reduction across depth
- [`aggregate_depth`](aggregate_depth.md): a reduction of your own

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="squeeze.html">
    <span class="label">Previous</span>
    <span class="title">squeeze</span>
  </a>
  <a class="next-link" href="sum_depth.html">
    <span class="label">Next</span>
    <span class="title">sum_depth</span>
  </a>
</div>
