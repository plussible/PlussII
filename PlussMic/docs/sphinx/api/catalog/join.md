<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5fa1895626ba -->

# Catalog::join

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::join(const pluss::kindle::Catalog& other, std::string collision_suffix = "_right") const
pluss::kindle::Catalog pluss::kindle::Catalog::join(const pluss::kindle::Catalog& other, const CatalogJoinSpec& spec, const CatalogJoinOptions& options = {}) const
```

## What It Does

Puts two catalogs together. With no keys they sit side by side; with keys, rows are matched on the key values and the `how` of the spec decides which rows are kept. Every record is kept and counted: a row with no partner gets missing values rather than disappearing.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The right-hand catalog. |
| `collision_suffix` | For the no-key form: added to a right key whose name the left catalog has; default `_right`. |
| `spec` | Which keys, which rows to keep, the contract and the suffix. |
| `options` | How keys of different lengths are treated, and whether same-named key columns are merged. |

### Join spec and options fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `how` | ``pluss::relational::JoinHow`` | `Inner` | Which rows are kept. `Inner` only rows with a partner; `Left` every left row; `Right` every right row; `Outer` every row of both; `Cross` every left row with every right row; `LeftOnly` the left rows with no partner; `RightOnly` the right rows with no partner. |
| `left_keys` | ``std::vector<std::string>`` | `{}` | The keys of the left catalog that are compared. Without keys the catalogs are placed side by side. |
| `right_keys` | ``std::vector<std::string>`` | `{}` | The keys of the right catalog compared with the left keys, in the same order. |
| `validate` | ``std::optional<pluss::relational::RelationshipCardinality>`` | `none` | A contract the keys must meet: `OneToOne`, `OneToMany`, `ManyToOne` or `ManyToMany`. A join that contradicts it raises an error; without it nothing is checked. |
| `right_suffix` | ``std::string`` | `"_right"` | Added to a right key whose name the left catalog already has, so no key is lost. |
| `ragged` | ``pluss::mic::Policy::Ragged`` | `the relational defaults` | How keys of different lengths are treated: every record is kept and a row with no partner gets missing values. The domain, alignment and loss fields are explained under `Catalog::add`. |
| `coalesce_keys` | ``bool`` | `true` | A left key and its right partner with the same name become one key, but only when the result cannot hold right-only rows, so no value is lost. False keeps both. |

## Returns

A new `Catalog`. For counts of what the join kept and lost, use `join_detailed`.

## Errors

Raises `pluss::Error` when a named key does not exist, when the number of left and right keys differs, when a contract in `validate` is broken, or when a catalog was declared without a value.

## Practical Examples

### Example 1

Without keys the two catalogs sit side by side; a clashing name gets the suffix.

<!-- example: kindle/reference/catalog/join_1.cpp -->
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
  std::cout << people.join(scores) << "\n";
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
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
id_right                 | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the suffix.

<!-- example: kindle/reference/catalog/join_2.cpp -->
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
  std::cout << people.join(scores, "_scores") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [id, city, id_scores, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
id_scores                | Series       | Series[float64]  | 3       | [2, 3, 5]                                        
score                    | Series       | Series[float64]  | 3       | [20, 30, 50]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Join on a key: only the rows both have.

<!-- example: kindle/reference/catalog/join_3.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  std::cout << people.join(scores, spec) << "\n";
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

### Example 4

`Left` keeps every left row; rows with no partner get missing values.

<!-- example: kindle/reference/catalog/join_4.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Left;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 5

`Right` keeps every right row.

<!-- example: kindle/reference/catalog/join_5.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Right;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 6

`Outer` keeps every row of both.

<!-- example: kindle/reference/catalog/join_6.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::Outer;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 7

`Cross` pairs every left row with every right row.

<!-- example: kindle/reference/catalog/join_7.cpp -->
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
      {"score", Stream(pluss::make_series({20.0, 30.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.how = pluss::relational::JoinHow::Cross;
  std::cout << people.join(scores, spec) << "\n";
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
id                       | Series       | Series[float64]  | 8       | [1, 1, 2, ..., 4]                                
city                     | Note         | Note             | 8       | [Accra, Accra, Tema, ..., Wa]                    
score                    | Series       | Series[float64]  | 8       | [20, 30, 20, ..., 30]                            
========================================================================================================================
```
<!-- /example -->

### Example 8

`LeftOnly` keeps the left rows that have no partner.

<!-- example: kindle/reference/catalog/join_8.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::LeftOnly;
  std::cout << people.join(scores, spec) << "\n";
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
id                       | Series       | Series[float64]  | 2       | [1, 4]                                           
city                     | Note         | Note             | 2       | [Accra, Wa]                                      
score                    | Series       | Series[float64]  | 2       | [NULL, NULL]                                     
========================================================================================================================
```
<!-- /example -->

### Example 9

`RightOnly` keeps the right rows that have no partner.

<!-- example: kindle/reference/catalog/join_9.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.how = pluss::relational::JoinHow::RightOnly;
  std::cout << people.join(scores, spec) << "\n";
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
id                       | Series       | Series[float64]  | 1       | [NULL]                                           
city                     | Note         | Note             | 1       | [NULL]                                           
id_right                 | Series       | Series[float64]  | 1       | [5]                                              
score                    | Series       | Series[float64]  | 1       | [50]                                             
========================================================================================================================
```
<!-- /example -->

### Example 10

A suffix for a clashing name that is not a key.

<!-- example: kindle/reference/catalog/join_10.cpp -->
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
      {"city", Stream(pluss::make_note({"Tema", "Ho", "Kumasi"}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  std::cout << people.join(scores, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, city_right]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
city_right               | Note         | Note             | 2       | [Tema, Ho]                                       
========================================================================================================================
```
<!-- /example -->

### Example 11

Keep both key columns instead of merging them.

<!-- example: kindle/reference/catalog/join_11.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  pluss::kindle::CatalogJoinOptions options;
  options.coalesce_keys = false;
  std::cout << people.join(scores, spec, options) << "\n";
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
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
id_right                 | Series       | Series[float64]  | 2       | [2, 3]                                           
score                    | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 12

A contract: one left row for each right row. Met here, so the join runs.

<!-- example: kindle/reference/catalog/join_12.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.validate = pluss::relational::RelationshipCardinality::OneToOne;
  std::cout << people.join(scores, spec) << "\n";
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

### Example 13

An error: a contract the keys break is refused.

<!-- example: kindle/reference/catalog/join_13.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 1.0, 2.0}))},
      {"city", Stream(pluss::make_note({"a", "b", "c"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"id"};
  spec.right_keys = {"id"};
  spec.validate = pluss::relational::RelationshipCardinality::OneToOne;
  try {
    std::cout << people.join(scores, spec) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Catalog::join: left keys repeat, contradicting the declared one-to-one contract
```
<!-- /example -->

### Example 14

An error: a key must exist.

<!-- example: kindle/reference/catalog/join_14.cpp -->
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
  pluss::kindle::CatalogJoinSpec spec;
  spec.left_keys = {"height"};
  spec.right_keys = {"id"};
  try {
    std::cout << people.join(scores, spec) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Catalog::join: left catalog has no key 'height'
```
<!-- /example -->

### Example 15

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/join_15.cpp -->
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
    std::cout << none.join(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "join: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
join: Catalog::join: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join_detailed`](join_detailed.md): the same with a report
- [`merge`](merge.md): a shorter form
- [`audit_keys`](audit_keys.md): check the keys first

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="join_detailed.html">
    <span class="label">Next</span>
    <span class="title">join_detailed</span>
  </a>
</div>
