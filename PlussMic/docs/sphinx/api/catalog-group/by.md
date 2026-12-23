<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6cb569a7592f -->

# CatalogGroupBuilder::by

[Back to CatalogGroupBuilder API Reference](../../catalog_group_accessor_api_reference)

## Signature

```cpp
pluss::kindle::CatalogGrouped pluss::kindle::CatalogGroupBuilder::by(std::string_view key) const
pluss::kindle::CatalogGrouped pluss::kindle::CatalogGroupBuilder::by(std::initializer_list<std::string_view> keys) const
pluss::kindle::CatalogGrouped pluss::kindle::CatalogGroupBuilder::by(pluss::msharp::RangeView::Of<std::string_view> keys) const
```

## What It Does

Names the key or keys to group by and gives back a grouped catalog, on which `sum`, `mean`, `count` and the other group operations run.

## Parameters

| Parameter | Meaning |
|---|---|
| `key / keys` | The key, or keys, whose values define the groups. |

## Returns

A `CatalogGrouped`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Group by one key and add up the others.

<!-- example: kindle/reference/catalog_group/by_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.group().by("city").sum("sales") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, sales_sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
sales_sum                | Series       | Series[float64]  | 2       | [90, 60]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

The groups as separate catalogs; the map has no order, so the names are sorted before printing.

<!-- example: kindle/reference/catalog_group/by_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  auto groups = data.group().by("city").split();
  std::vector<std::string> names;
  for (const auto& entry : groups) names.push_back(entry.first);
  std::sort(names.begin(), names.end());
  for (const auto& name : names) std::cout << name << " " << groups.at(name).nentries() << "\n";
  return 0;
}
```

Output

```text
Accra 3
Tema 2
```
<!-- /example -->

### Example 3

Several keys with a braced list.

<!-- example: kindle/reference/catalog_group/by_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << data.group().by({"city", "kind"}).sum("sales") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, kind, sales_sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 4       | [Accra, Tema, Accra, Tema]                       
kind                     | Note         | Note             | 4       | [a, a, b, b]                                     
sales_sum                | Series       | Series[float64]  | 4       | [60, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

Several keys with a vector.

<!-- example: kindle/reference/catalog_group/by_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  const std::vector<std::string_view> keys = {"city", "kind"};
  std::cout << data.group().by(keys).count() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, kind, sales_count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 4       | [Accra, Tema, Accra, Tema]                       
kind                     | Note         | Note             | 4       | [a, a, b, b]                                     
sales_count              | Series       | Series[int64]    | 4       | [2, 1, 1, 1]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

Group options set in `group(options)`.

<!-- example: kindle/reference/catalog_group/by_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  pluss::table::DataFrame::GroupOptions options;
  std::cout << data.group(options).by("city").mean("sales") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, sales_mean]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
sales_mean               | Series       | Series[float64]  | 2       | [30, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the key must exist.

<!-- example: kindle/reference/catalog_group/by_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}))},
      {"kind", Stream(pluss::make_note({"a", "a", "b", "b", "a"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.group().by("zzz").sum("sales") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
by: Catalog::group().by: unknown key 'zzz'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog_group/by_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.group().by("a").count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "by: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
by: Catalog::group: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
</div>
