<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1bcb93fd1da8 -->

# Registry::load_json

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_json(std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load_json(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a JSON file of records into a registry, one track per track. A track a record lacks is missing for that record.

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

Load a file written by `save_json`.

<!-- example: scribble/reference/registry/load_json_1.cpp -->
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
  data.save_json("registry_demo.json");
  std::cout << Registry::load_json("registry_demo.json") << "\n";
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

<!-- example: scribble/reference/registry/load_json_2.cpp -->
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
  data.save_json("registry_ragged.json");
  std::cout << Registry::load_json("registry_ragged.json") << "\n";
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

Read only the first records.

<!-- example: scribble/reference/registry/load_json_3.cpp -->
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
  data.save_json("registry_states.json");
  std::cout << Registry::load_json("registry_states.json", pluss::loader::config_from({{"ncases", 2}})) << "\n";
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

<!-- example: scribble/reference/registry/load_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_json("missing.json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_json: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_json: loader::read_json_raw_batch: failed to open file 'missing.json'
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
