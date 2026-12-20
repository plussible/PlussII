<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6a97b7a1f6a3 -->

# Catalog::save_as

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::save_as(std::string_view target_type, std::string_view filename, const pluss::loader::Config& config = {}) const
```

## What It Does

Writes a file in a format named at run time, instead of calling the saver for that format.

## Parameters

| Parameter | Meaning |
|---|---|
| `target_type` | The format: `csv`, `json`, `txt`, `parquet` or `excel`. |
| `filename` | The file to write. |
| `config` | Writer settings. |

## Returns

Nothing; the file is written.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Write by format name.

<!-- example: kindle/reference/catalog/save_as_1.cpp -->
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
  data.save_as("csv", "catalog_demo.csv");
  std::cout << Catalog::load_csv("catalog_demo.csv") << "\n";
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
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Settings through a config.

<!-- example: kindle/reference/catalog/save_as_2.cpp -->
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
  data.save_as("csv", "catalog_demo.csv", pluss::loader::config_from({}));
  std::cout << Catalog::load_csv("catalog_demo.csv") << "\n";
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
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Other formats.

<!-- example: kindle/reference/catalog/save_as_3.cpp -->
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
  data.save_as("json", "catalog_demo.json");
  std::cout << Catalog::load_json("catalog_demo.json") << "\n";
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
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the format name must be one that is known.

<!-- example: kindle/reference/catalog/save_as_4.cpp -->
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
  try {
    data.save_as("xyz", "catalog_demo.xyz");
  } catch (const pluss::Error& e) {
    std::cout << "save_as: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_as: Catalog::save_as: unsupported target type 'xyz'
```
<!-- /example -->

## See Also

- [`save_csv`](save_csv.md): the CSV saver
- [`load`](load.md): read by format name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample.html">
    <span class="label">Previous</span>
    <span class="title">sample</span>
  </a>
  <a class="next-link" href="save_csv.html">
    <span class="label">Next</span>
    <span class="title">save_csv</span>
  </a>
</div>
