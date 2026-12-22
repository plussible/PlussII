<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 614e3bc7b3d7 -->

# Registry::load_csv

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_csv(std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load_csv(std::string_view filepath, const pluss::loader::ReadCsvOptions& options)
static pluss::scribble::Registry pluss::scribble::Registry::load_csv(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a CSV file into a registry: one track per column, named by the header. Whole-number columns become integers, decimals numbers, text a `Note`; empty cells are missing.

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

Load a file written by `save_csv`.

<!-- example: scribble/reference/registry/load_csv_1.cpp -->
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
  data.save_csv("registry_demo.csv");
  std::cout << Registry::load_csv("registry_demo.csv") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=4
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 4      | [Accra, Tema, Ho, Wa]
score | Series | 4      | [3, 1, 4, 2]
========================================================================================================================
```
<!-- /example -->

### Example 2

Tracks of different lengths come back with their own lengths.

<!-- example: scribble/reference/registry/load_csv_2.cpp -->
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
  data.save_csv("registry_ragged.csv");
  std::cout << Registry::load_csv("registry_ragged.csv") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2 to 4
------------------------------------------------------------------------------------------------------------------------
track  | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
score  | Series | 4      | [3, 1, 4, 2]
visits | Series | 2      | [10, 20]
========================================================================================================================
```
<!-- /example -->

### Example 3

Read only the first states.

<!-- example: scribble/reference/registry/load_csv_3.cpp -->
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
  data.save_csv("registry_states.csv");
  pluss::loader::ReadCsvOptions options;
  options.ncases = 2;
  std::cout << Registry::load_csv("registry_states.csv", options) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
city  | Note   | 2      | [Accra, Tema]
score | Series | 2      | [3, 1]
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the file must exist.

<!-- example: scribble/reference/registry/load_csv_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_csv("missing.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_csv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_csv: load_csv: failed to open file 'missing.csv'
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
