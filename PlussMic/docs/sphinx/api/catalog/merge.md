<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f0bd84044918 -->

# Catalog::merge

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::merge(const pluss::kindle::Catalog& other, std::string_view on, std::string_view how = "inner") const
```

## What It Does

Joins two catalogs on one key that has the same name in both. A short form of `join`.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand catalog. |
| `on` | The key, present in both catalogs. |
| `how` | `inner` (default), `left`, `right` or `outer`. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Inner by default: the rows both have.

<!-- example: kindle/reference/catalog/merge_1.cpp -->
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
  std::cout << people.merge(scores, "id") << "\n";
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
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
score                    | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

`left` keeps every left row.

<!-- example: kindle/reference/catalog/merge_2.cpp -->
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
  std::cout << people.merge(scores, "id", "left") << "\n";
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
score                    | Series       | Series[float64]  | 4       | [NULL, 20, 30, NULL]                             
========================================================================================================================
```
<!-- /example -->

### Example 3

`right` keeps every right row.

<!-- example: kindle/reference/catalog/merge_3.cpp -->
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
  std::cout << people.merge(scores, "id", "right") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [id, city, id_right, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 3       | [2, 3, NULL]                                     
city                     | Note         | Note             | 3       | [Tema, Ho, NULL]                                 
id_right                 | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

`outer` keeps every row of both.

<!-- example: kindle/reference/catalog/merge_4.cpp -->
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
  std::cout << people.merge(scores, "id", "outer") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [id, city, id_right, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 5       | [1, 2, 3, ..., NULL]                             
city                     | Note         | Note             | 5       | [Accra, Tema, Ho, ..., NULL]                     
id_right                 | Series       | Series[float64]  | 5       | [NULL, 2, 3, ..., 5]                             
score                    | Series       | Series[float64]  | 5       | [NULL, 20, 30, ..., 50]                          
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the key must exist in both catalogs.

<!-- example: kindle/reference/catalog/merge_5.cpp -->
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
  try {
    std::cout << people.merge(scores, "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Catalog::merge: left catalog has no key 'height'
```
<!-- /example -->

### Example 6

An error: the way must be one that is known.

<!-- example: kindle/reference/catalog/merge_6.cpp -->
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
  try {
    std::cout << people.merge(scores, "id", "sideways") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Catalog::merge: how must be inner, left, right or outer, got 'sideways'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/merge_7.cpp -->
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
    std::cout << none.merge(none, "id") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "merge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
merge: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): several keys and a contract
- [`unify`](unify.md): keys with different names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="median.html">
    <span class="label">Previous</span>
    <span class="title">median</span>
  </a>
  <a class="next-link" href="min.html">
    <span class="label">Next</span>
    <span class="title">min</span>
  </a>
</div>
