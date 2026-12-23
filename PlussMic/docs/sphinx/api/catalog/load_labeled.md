<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bff4608ff273 -->

# Catalog::load_labeled

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_labeled(std::string_view filepath, std::string_view label_field, const pluss::loader::ReadCsvOptions& options = {})
```

## What It Does

Reads a CSV file and makes one column the entry labels, kept as a key named `_label` while the other columns become keys.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |
| `label_field` | The column to use as labels. |
| `options` | `pluss::loader::ReadCsvOptions` for the read; default none. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The label column is read as a key named `_label`, and its values are the entry labels.

<!-- example: kindle/reference/catalog/load_labeled_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("catalog_demo.csv");
  std::cout << Catalog::load_labeled("catalog_demo.csv", "city") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, _label]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
_label                   | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

Read only the first rows through the options.

<!-- example: kindle/reference/catalog/load_labeled_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("catalog_demo.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Catalog::load_labeled("catalog_demo.csv", "city", options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, _label]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[int64]    | 2       | [3, 1]                                           
_label                   | Note         | Note             | 2       | [Accra, Tema]                                    
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the label column must exist.

<!-- example: kindle/reference/catalog/load_labeled_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_csv("catalog_demo.csv");
  try {
    std::cout << Catalog::load_labeled("catalog_demo.csv", "height") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_labeled: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_labeled: Catalog::load_labeled: label field not found 'height'
```
<!-- /example -->

## See Also

- [`load_csv`](load_csv.md): read without labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_json.html">
    <span class="label">Previous</span>
    <span class="title">load_json</span>
  </a>
  <a class="next-link" href="load_parquet.html">
    <span class="label">Next</span>
    <span class="title">load_parquet</span>
  </a>
</div>
