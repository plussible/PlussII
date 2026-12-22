<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9b51664f787a -->

# Registry::load_excel

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_excel(std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load_excel(std::string_view filepath, const pluss::loader::ReadExcelOptions& options)
static pluss::scribble::Registry pluss::scribble::Registry::load_excel(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads an Excel workbook into a registry, one track per column of the sheet.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |
| `config / options` | Reader settings: `pluss::loader::config_from({...})`, or for CSV `pluss::loader::ReadCsvOptions`. Common settings are `ncases` (read only the first states). |

## Returns

A new `Registry` with one track per column.

## Errors

Raises `pluss::Error` when the file cannot be opened or read.

## Practical Examples

### Example 1

Load a file written by `save_excel`.

<!-- example: scribble/reference/registry/load_excel_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_excel("registry_demo.xlsx");
  std::cout << Registry::load_excel("registry_demo.xlsx") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=4
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

Tracks of different lengths come back with their own lengths.

<!-- example: scribble/reference/registry/load_excel_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  data.save_excel("registry_ragged.xlsx");
  std::cout << Registry::load_excel("registry_ragged.xlsx") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
field  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 2      | [10, 20]
========================================================================================================================
```
<!-- /example -->

### Example 3

Read from a named sheet through the options.

<!-- example: scribble/reference/registry/load_excel_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_excel("registry_sheet.xlsx");
  pluss::loader::ReadExcelOptions options;
  options.sheet_index = 0;
  std::cout << Registry::load_excel("registry_sheet.xlsx", options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  fields=2
states=4
------------------------------------------------------------------------------------------------------------------------
field | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the file must exist.

<!-- example: scribble/reference/registry/load_excel_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_excel("missing.xlsx") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_excel: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_excel: read_excel_raw_batch: failed to open workbook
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
