<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 59ea398e86f1 -->

# Catalog::drop_duplicates

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::drop_duplicates(bool keep_first = true, bool keep_last = false) const
pluss::kindle::Catalog pluss::kindle::Catalog::drop_duplicates(pluss::msharp::RangeView::Of<std::string_view> keys, bool keep_first = true, bool keep_last = false) const
```

## What It Does

Removes rows that repeat another row. With no keys given, all keys are compared.

## Parameters

| Parameter | Meaning |
|---|---|
| `keys` | The keys to compare; without them every key. |
| `keep_first` | True (default) keeps the first of each set of equal rows. |
| `keep_last` | True keeps the last. Both false drops every row that has a twin. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A row is a duplicate when every key repeats an earlier row.

<!-- example: kindle/reference/catalog/drop_duplicates_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Tema, Ho]                                
score                    | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 2

Keep the last of each set of equal rows instead of the first.

<!-- example: kindle/reference/catalog/drop_duplicates_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(false, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Ho, Tema]                                
score                    | Series       | Series[float64]  | 3       | [1, 3, 2]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

Keep neither: drop every row that has a twin.

<!-- example: kindle/reference/catalog/drop_duplicates_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(false, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 1       | [Ho]                                             
score                    | Series       | Series[float64]  | 1       | [3]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

Compare on some keys only.

<!-- example: kindle/reference/catalog/drop_duplicates_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.drop_duplicates(std::vector<std::string_view>{"city"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Tema, Ho]                                
score                    | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

A ragged catalog: an absent entry and a missing entry are different things.

<!-- example: kindle/reference/catalog/drop_duplicates_5.cpp -->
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
  std::cout << data.drop_duplicates() << "\n";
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
score                    | Series       | Series[float64]  | 5       | [3, 1, 4, ..., 5]                                
visits                   | Series       | Series[float64]  | 3       | [10, 20, 30]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the key must exist.

<!-- example: kindle/reference/catalog/drop_duplicates_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  try {
    std::cout << data.drop_duplicates(std::vector<std::string_view>{"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_duplicates: Catalog::drop_duplicates: unknown key 'height'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/drop_duplicates_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.drop_duplicates() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "drop_duplicates: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop_duplicates: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`duplicated`](duplicated.md): mark them instead
- [`repeated`](repeated.md): mark every member of a repeated set

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="drop.html">
    <span class="label">Previous</span>
    <span class="title">drop</span>
  </a>
  <a class="next-link" href="dropinf.html">
    <span class="label">Next</span>
    <span class="title">dropinf</span>
  </a>
</div>
