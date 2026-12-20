<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6333b43aa253 -->

# Catalog::save_excel

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::save_excel(std::string_view filename) const
void pluss::kindle::Catalog::save_excel(std::string_view filename, const pluss::loader::Config& config) const
```

## What It Does

Writes the catalog to an Excel workbook, one sheet.

## Parameters

| Parameter | Meaning |
|---|---|
| `filename` | The file to write; an existing file is replaced. |
| `config` | Writer settings as `pluss::loader::config_from`; without them the defaults. |

## Returns

Nothing; the file is written.

## Errors

Raises `pluss::Error` when the catalog was declared without a value or the file cannot be written.

## Practical Examples

### Example 1

Save a catalog, then read it back.

<!-- example: kindle/reference/catalog/save_excel_1.cpp -->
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

Keys of different lengths are saved with their own lengths.

<!-- example: kindle/reference/catalog/save_excel_2.cpp -->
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

An error: a catalog declared without a value cannot be saved.

<!-- example: kindle/reference/catalog/save_excel_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_excel("catalog_none.xlsx");
  } catch (const pluss::Error& e) {
    std::cout << "save_excel: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_excel: Catalog::save_excel: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`load_excel`](load_excel.md): read it back
- [`save_as`](save_as.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_csv.html">
    <span class="label">Previous</span>
    <span class="title">save_csv</span>
  </a>
  <a class="next-link" href="save_json.html">
    <span class="label">Next</span>
    <span class="title">save_json</span>
  </a>
</div>
