<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e11693dd6c59 -->

# Catalog::bottom

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::bottom(std::string_view key, std::int64_t n) const
```

## What It Does

Keeps the `n` rows with the smallest values of one key. Every other key follows, so each row stays together.

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key whose values decide. It must hold numbers, times or durations. |
| `n` | How many rows to keep; at most the number of rows. It must not be negative. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the key does not exist, when `n` is negative, and when the catalog was declared without a value.

## Practical Examples

### Example 1

The two rows with the smallest score.

<!-- example: kindle/reference/catalog/bottom_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.bottom("score", 2) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
score                    | Series       | Series[float64]  | 2       | [1, 1]                                           
visits                   | Series       | Series[float64]  | 2       | [20, 40]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

Asking for more rows than there are keeps every row, in order of the key.

<!-- example: kindle/reference/catalog/bottom_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.bottom("score", 50) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Tema, Ho, Accra, ..., Wa]                       
score                    | Series       | Series[float64]  | 5       | [1, 1, 3, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [20, 40, 10, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value is never among the winners.

<!-- example: kindle/reference/catalog/bottom_3.cpp -->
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
  std::cout << data.bottom("score", 2) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [2, 3]                                           
visits                   | Series       | Series[float64]  | 2       | [40, 10]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

On a ragged catalog each key keeps the entries of the chosen rows that it has.

<!-- example: kindle/reference/catalog/bottom_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.bottom("score", 2) << "\n";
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
score                    | Series       | Series[float64]  | 2       | [1, 1]                                           
visits                   | Series       | Series[float64]  | 1       | [20]                                             
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the key must exist.

<!-- example: kindle/reference/catalog/bottom_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.bottom("height", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Catalog::bottom: unknown key 'height'
```
<!-- /example -->

### Example 6

An error: the count cannot be negative.

<!-- example: kindle/reference/catalog/bottom_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.bottom("score", -1) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Catalog::bottom: n must be >= 0
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/bottom_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.bottom("score", 2) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "bottom: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bottom: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`top`](top.md): the other end
- [`sort`](sort.md): order the whole catalog
- [`head`](head.md): the first rows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bfill.html">
    <span class="label">Previous</span>
    <span class="title">bfill</span>
  </a>
  <a class="next-link" href="bucketize.html">
    <span class="label">Next</span>
    <span class="title">bucketize</span>
  </a>
</div>
