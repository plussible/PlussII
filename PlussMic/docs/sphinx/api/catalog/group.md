<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 14d0032da3e0 -->

# Catalog::group

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::CatalogGroupBuilder pluss::kindle::Catalog::group() const
pluss::kindle::CatalogGroupBuilder pluss::kindle::Catalog::group(const pluss::table::DataFrame::GroupOptions& options) const
pluss::kindle::CatalogGroupBuilder pluss::kindle::Catalog::group(const pluss::table::DataFrame::GroupOptions& options, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

Starts a grouping. `group()` only binds the catalog and the options; `by` names the key to group by and gives a grouped catalog on which `sum`, `mean`, `count` and the other group operations run.

## Parameters

| Parameter | Meaning |
|---|---|
| `options` | Grouping settings; `dropnull` (default true) leaves out entries whose group key is missing. |
| `policy` | How keys of different lengths line up. |

## Returns

A `CatalogGroupBuilder`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Group by a key and add up the others.

<!-- example: kindle/reference/catalog/group_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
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
sales_sum                | Series       | Series[float64]  | 2       | [40, 60]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

Options for grouping; here missing group keys are kept.

<!-- example: kindle/reference/catalog/group_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::DataFrame::GroupOptions options;
  options.dropnull = false;
  std::cout << data.group(options).by("city").count() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, sales_count]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
sales_count              | Series       | Series[int64]    | 2       | [2, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

Options and a policy for keys of different lengths.

<!-- example: kindle/reference/catalog/group_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Tema"}))},
      {"sales", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  pluss::table::DataFrame::GroupOptions options;
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Reduce);
  std::cout << data.group(options, policy).by("city").mean("sales") << "\n";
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
sales_mean               | Series       | Series[float64]  | 2       | [20, 30]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/group_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.group().by("a").count() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "group: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
group: Catalog::group: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="grep.html">
    <span class="label">Previous</span>
    <span class="title">grep</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>
