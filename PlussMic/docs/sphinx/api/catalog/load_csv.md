<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a40b979a96b3 -->

# Catalog::load_csv

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_csv(std::string_view filepath)
static pluss::kindle::Catalog pluss::kindle::Catalog::load_csv(std::string_view filepath, const pluss::loader::ReadCsvOptions& options)
```

## What It Does

Reads a CSV file into a catalog: one key per column, named by the header. Whole-number columns become integers, decimals numbers, text a `Note`; empty cells are missing.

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

Load a file written by `save_csv`.

<!-- example: kindle/reference/catalog/load_csv_1.cpp -->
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

Keys of different lengths come back with their own lengths.

<!-- example: kindle/reference/catalog/load_csv_2.cpp -->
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
  data.save_csv("catalog_ragged.csv");
  std::cout << Catalog::load_csv("catalog_ragged.csv") << "\n";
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

Read only the first rows.

<!-- example: kindle/reference/catalog/load_csv_3.cpp -->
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
  data.save_csv("catalog_rows.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Catalog::load_csv("catalog_rows.csv", options) << "\n";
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

<!-- example: kindle/reference/catalog/load_csv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_csv("missing.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_csv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_csv: Catalog::load_csv: failed to open file 'missing.csv'
```
<!-- /example -->

## See Also

- [`save_csv`](save_csv.md): write the same format
- [`load`](load.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load.html">
    <span class="label">Previous</span>
    <span class="title">load</span>
  </a>
  <a class="next-link" href="load_excel.html">
    <span class="label">Next</span>
    <span class="title">load_excel</span>
  </a>
</div>
