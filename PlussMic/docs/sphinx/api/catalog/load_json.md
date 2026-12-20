<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 458082e3b6a2 -->

# Catalog::load_json

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_json(std::string_view filepath)
static pluss::kindle::Catalog pluss::kindle::Catalog::load_json(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a JSON file of records into a catalog, one key per field. A field a record lacks is missing for that record.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |
| `config / options` | Reader settings: `pluss::loader::config_from({...})`, or for CSV `pluss::loader::ReadCsvOptions`. Common settings are `ncases` (read only the first rows). |

## Returns

A new `Catalog` with one key per column.

## Errors

Raises `pluss::Error` when the file cannot be opened or read.

## Practical Examples

### Example 1

Load a file written by `save_json`.

<!-- example: kindle/reference/catalog/load_json_1.cpp -->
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

### Example 2

Keys of different lengths come back with their own lengths.

<!-- example: kindle/reference/catalog/load_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  data.save_json("catalog_ragged.json");
  std::cout << Catalog::load_json("catalog_ragged.json") << "\n";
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
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[int64]    | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

Read only the first records.

<!-- example: kindle/reference/catalog/load_json_3.cpp -->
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
  data.save_json("catalog_rows.json");
  std::cout << Catalog::load_json("catalog_rows.json", pluss::loader::config_from({{"ncases", 2}})) << "\n";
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

### Example 4

An error: the file must exist.

<!-- example: kindle/reference/catalog/load_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_json("missing.json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_json: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_json: Catalog::load_json: failed to open file 'missing.json'
```
<!-- /example -->

## See Also

- [`save_json`](save_json.md): write the same format
- [`load`](load.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_excel.html">
    <span class="label">Previous</span>
    <span class="title">load_excel</span>
  </a>
  <a class="next-link" href="load_labeled.html">
    <span class="label">Next</span>
    <span class="title">load_labeled</span>
  </a>
</div>
