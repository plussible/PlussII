<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fbe2eae18ee2 -->

# Catalog::load

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load(std::string_view source_type, std::string_view filepath)
static pluss::kindle::Catalog pluss::kindle::Catalog::load(std::string_view source_type, std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a file whose format is named at run time, instead of calling the loader for that format.

## Parameters

| Parameter | Meaning |
|---|---|
| `source_type` | The format: `csv`, `json`, `txt`, `parquet` or `excel`. |
| `filepath` | The file to read. |
| `config` | Reader settings. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Pick the format by name.

<!-- example: kindle/reference/catalog/load_1.cpp -->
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
  std::cout << Catalog::load("csv", "catalog_demo.csv") << "\n";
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

<!-- example: kindle/reference/catalog/load_2.cpp -->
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
  std::cout << Catalog::load("csv", "catalog_demo.csv", pluss::loader::config_from({{"ncases", 2}})) << "\n";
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
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
score                    | Series       | Series[int64]    | 2       | [3, 1]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

Other formats work the same way.

<!-- example: kindle/reference/catalog/load_3.cpp -->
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
  data.save_json("catalog_demo.json");
  std::cout << Catalog::load("json", "catalog_demo.json") << "\n";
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

<!-- example: kindle/reference/catalog/load_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load("xyz", "catalog_demo.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Catalog::load: unsupported source type 'xyz'
```
<!-- /example -->

## See Also

- [`load_csv`](load_csv.md): the CSV loader
- [`save_as`](save_as.md): write by format name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="lengthen.html">
    <span class="label">Previous</span>
    <span class="title">lengthen</span>
  </a>
  <a class="next-link" href="load_csv.html">
    <span class="label">Next</span>
    <span class="title">load_csv</span>
  </a>
</div>
