<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b7f63c8f7295 -->

# Catalog::tally

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::tally(std::int64_t top_n = 0, bool dropnull = true) const
pluss::kindle::Catalog pluss::kindle::Catalog::tally(pluss::msharp::RangeView::Of<std::string_view> keys, std::int64_t top_n = 0, bool dropnull = true) const
```

## What It Does

Counts how often each distinct value appears in each key, most frequent first.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to count; without them every key. |
| `top_n` | How many of the most frequent values to keep; 0 (default) keeps all. |
| `dropnull` | True (default) leaves missing values out; false counts them as a value. |

## Returns

A new `Catalog` of values and counts for each key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

How often each value appears in each key, most frequent first.

<!-- example: kindle/reference/catalog/tally_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Ho, Tema]                                
score                    | Series       | Series[float64]  | 3       | [3, 2, 1]                                        
count                    | Series       | Series[int64]    | 3       | [2, 1, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

Only the most frequent values: `top_n` keeps that many.

<!-- example: kindle/reference/catalog/tally_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally(1) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 1       | [Accra]                                          
score                    | Series       | Series[float64]  | 1       | [3]                                              
count                    | Series       | Series[int64]    | 1       | [2]                                              
========================================================================================================================
```
<!-- /example -->

### Example 3

Choose the keys to count.

<!-- example: kindle/reference/catalog/tally_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.tally(std::vector<std::string_view>{"city"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Ho, Tema]                                
count                    | Series       | Series[int64]    | 3       | [2, 1, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 4

A missing value is left out by default.

<!-- example: kindle/reference/catalog/tally_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.tally() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 2       | [1, 2]                                           
count                    | Series       | Series[int64]    | 2       | [2, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 5

With `dropnull` false, missing values are counted as a value.

<!-- example: kindle/reference/catalog/tally_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 9.0, 1.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  std::cout << data.tally(0, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[float64]  | 3       | [1, NULL, 2]                                     
count                    | Series       | Series[int64]    | 3       | [2, 1, 1]                                        
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a named key must exist.

<!-- example: kindle/reference/catalog/tally_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.tally(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tally: Catalog::tally: unknown key 'height'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/tally_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.tally() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "tally: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
tally: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`mode`](mode.md): only the most frequent
- [`ndistinct`](ndistinct.md): how many different values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="tfidf.html">
    <span class="label">Next</span>
    <span class="title">tfidf</span>
  </a>
</div>
