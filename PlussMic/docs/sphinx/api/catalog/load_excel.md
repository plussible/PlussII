<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4716811d4a04 -->

# Catalog::load_excel

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_excel(std::string_view filepath)
static pluss::kindle::Catalog pluss::kindle::Catalog::load_excel(std::string_view filepath, const pluss::loader::ReadExcelOptions& options)
```

## What It Does

Reads an Excel workbook into a catalog, one key per column of the sheet.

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

Load a file written by `save_excel`.

<!-- example: kindle/reference/catalog/load_excel_1.cpp -->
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
  data.save_excel("catalog_demo.xlsx");
  std::cout << Catalog::load_excel("catalog_demo.xlsx") << "\n";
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

<!-- example: kindle/reference/catalog/load_excel_2.cpp -->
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
  data.save_excel("catalog_ragged.xlsx");
  std::cout << Catalog::load_excel("catalog_ragged.xlsx") << "\n";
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

Read from a named sheet through the options.

<!-- example: kindle/reference/catalog/load_excel_3.cpp -->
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
  data.save_excel("catalog_sheet.xlsx");
  pluss::loader::ReadExcelOptions options;
  options.sheet_index = 0;
  std::cout << Catalog::load_excel("catalog_sheet.xlsx", options) << "\n";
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

An error: the file must exist.

<!-- example: kindle/reference/catalog/load_excel_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_excel("missing.xlsx") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_excel: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_excel: Catalog::load_excel: failed to open workbook
```
<!-- /example -->

## See Also

- [`save_excel`](save_excel.md): write the same format
- [`load`](load.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_csv.html">
    <span class="label">Previous</span>
    <span class="title">load_csv</span>
  </a>
  <a class="next-link" href="load_json.html">
    <span class="label">Next</span>
    <span class="title">load_json</span>
  </a>
</div>
