<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fd206150f556 -->

# Catalog::unify

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::unify(std::string_view left_on, const pluss::kindle::Catalog& right, std::string_view right_on = "", std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
pluss::kindle::Catalog pluss::kindle::Catalog::unify(pluss::msharp::RangeView::Of<std::string_view> left_on, const pluss::kindle::Catalog& right, pluss::msharp::RangeView::Of<std::string_view> right_on = {}, std::string_view how = "common", std::string right_suffix = "_right", std::string_view validate = "many_to_many") const
```

## What It Does

Joins two catalogs on keys, with the way of joining named by text. The right keys may have other names than the left ones.

## Parameters

| Parameter | Meaning |
|---|---|
| `left_on` | The key, or keys, of this catalog. |
| `right` | The right-hand catalog. |
| `right_on` | The matching keys of the right catalog; without them, the same names. |
| `how` | `common` (default, the rows both have), `keep_left`, `keep_right`, `unite` (every row), `cross`, `left_only` or `right_only`. |
| `right_suffix` | Added to a clashing right key; default `_right`. |
| `validate` | A contract on the keys: `one_to_one`, `one_to_many`, `many_to_one` or `many_to_many` (default, no check). |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Match one key to one key.

<!-- example: kindle/reference/catalog/unify_1.cpp -->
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
  std::cout << people.unify("id", scores) << "\n";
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

Keys with different names.

<!-- example: kindle/reference/catalog/unify_2.cpp -->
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
      {"person", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  std::cout << people.unify("id", scores, "person") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [id, city, person, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
person                   | Series       | Series[float64]  | 2       | [2, 3]                                           
score                    | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

Several keys at once.

<!-- example: kindle/reference/catalog/unify_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Stream(pluss::make_series({1.0, 1.0, 2.0}))},
      {"x", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  const auto scores = Catalog({
      {"a", Stream(pluss::make_series({1.0, 3.0}))},
      {"b", Stream(pluss::make_series({1.0, 2.0}))},
      {"y", Stream(pluss::make_series({5.0, 6.0}))},
  });
  const std::vector<std::string_view> on = {"a", "b"};
  std::cout << people.unify(on, scores, on) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=4
keys: [a, b, x, y]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, 3]                                           
b                        | Series       | Series[float64]  | 2       | [1, 2]                                           
x                        | Series       | Series[float64]  | 2       | [10, 30]                                         
y                        | Series       | Series[float64]  | 2       | [5, 6]                                           
========================================================================================================================
```
<!-- /example -->

### Example 4

`keep_left` keeps every left row.

<!-- example: kindle/reference/catalog/unify_4.cpp -->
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
  std::cout << people.unify("id", scores, "id", "keep_left") << "\n";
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

`unite` keeps every row of both.

<!-- example: kindle/reference/catalog/unify_5.cpp -->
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
  std::cout << people.unify("id", scores, "id", "unite") << "\n";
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
id                       | Series       | Series[float64]  | 5       | [1, 2, 3, ..., 5]                                
city                     | Note         | Note             | 5       | [Accra, Tema, Ho, ..., NULL]                     
score                    | Series       | Series[float64]  | 5       | [NULL, 20, 30, ..., 50]                          
========================================================================================================================
```
<!-- /example -->

### Example 6

`left_only` keeps the left rows with no partner.

<!-- example: kindle/reference/catalog/unify_6.cpp -->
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
  std::cout << people.unify("id", scores, "id", "left_only") << "\n";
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

### Example 7

A suffix for a clashing name.

<!-- example: kindle/reference/catalog/unify_7.cpp -->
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
      {"id", Stream(pluss::make_series({2.0, 3.0}))},
      {"city", Stream(pluss::make_note({"T", "H"}))},
  });
  std::cout << people.unify("id", scores, "id", "common", "_other") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, city_other]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 2       | [2, 3]                                           
city                     | Note         | Note             | 2       | [Tema, Ho]                                       
city_other               | Note         | Note             | 2       | [T, H]                                           
========================================================================================================================
```
<!-- /example -->

### Example 8

A contract on the keys: met here.

<!-- example: kindle/reference/catalog/unify_8.cpp -->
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
  std::cout << people.unify("id", scores, "id", "common", "_right", "one_to_one") << "\n";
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

### Example 9

An error: the way must be one that is known.

<!-- example: kindle/reference/catalog/unify_9.cpp -->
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
    std::cout << people.unify("id", scores, "id", "all") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unify: Catalog::unify: supported modes are 'common', 'keep_left', 'keep_right', 'unite', 'cross', 'left_only', and 'right_only'
```
<!-- /example -->

### Example 10

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/unify_10.cpp -->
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
    std::cout << none.unify("id", none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "unify: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unify: Catalog::unify: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): the same with a typed spec
- [`merge`](merge.md): one key of the same name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
  <a class="next-link" href="unique.html">
    <span class="label">Next</span>
    <span class="title">unique</span>
  </a>
</div>
