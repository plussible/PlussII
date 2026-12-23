<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 80fbfc6463de -->

# Catalog::match

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogFrameMatch pluss::kindle::Catalog::match(const pluss::kindle::Catalog& other, const pluss::table::FrameMatchOptions& options = {}) const
```

## What It Does

Brings two catalogs onto one set of keys, so they can be compared or combined key by key. Neither catalog is changed.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The catalog to match with. |
| `options` | Which keys and entries are kept. |

### Match options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `cases` | ``pluss::table::FrameMatchRule`` | `Unite` | Which entries are kept: `Unite` all, `Common` those both have, `KeepLeft`, `KeepRight`. |
| `features` | ``pluss::table::FrameMatchRule`` | `Unite` | Which keys are kept, by the same rules. |
| `repeated_cases` | ``pluss::table::RepeatedCaseRule`` | `PairInOrder` | What to do with an entry label that repeats: `PairInOrder` pairs repeats in order, `Reject` raises an error. |

## Returns

A `CatalogFrameMatch`: the matched `left` and `right` catalogs.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Both catalogs brought onto the same keys, in the same order.

<!-- example: kindle/reference/catalog/match_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto other = Catalog({
      {"city", Stream(pluss::make_note({"Ho", "Accra"}))},
      {"id", Stream(pluss::make_series({3.0, 1.0}))},
  });
  const auto matched = people.match(other);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 2       | [3, 1]                                           
city                     | Note         | Note             | 2       | [Ho, Accra]                                      
========================================================================================================================
```
<!-- /example -->

### Example 2

`Common` keeps only keys both have.

<!-- example: kindle/reference/catalog/match_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::Common;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [id]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=1
keys: [id]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

`Unite` keeps every key; a key one side lacks is absent there.

<!-- example: kindle/reference/catalog/match_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  const auto matched = people.match(scores);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[float64]  | 0       | []                                               
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
city                     | Note         | Note             | 0       | []                                               
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

`KeepLeft` keeps the left keys only.

<!-- example: kindle/reference/catalog/match_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::KeepLeft;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
city                     | Note         | Note             | 0       | []                                               
========================================================================================================================
```
<!-- /example -->

### Example 5

`KeepRight` keeps the right keys only.

<!-- example: kindle/reference/catalog/match_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::table::FrameMatchOptions options;
  options.features = pluss::table::FrameMatchRule::KeepRight;
  const auto matched = people.match(scores, options);
  std::cout << matched.left << "\n" << matched.right << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
score                    | Series       | Series[float64]  | 0       | []                                               
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [id, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/match_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    const auto matched = none.match(none);
    std::cout << matched.left << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "match: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
match: Catalog::match: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`conform`](conform.md): order the keys like another catalog
- [`compare`](compare.md): show the differences

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="mask.html">
    <span class="label">Previous</span>
    <span class="title">mask</span>
  </a>
  <a class="next-link" href="match_keys.html">
    <span class="label">Next</span>
    <span class="title">match_keys</span>
  </a>
</div>
