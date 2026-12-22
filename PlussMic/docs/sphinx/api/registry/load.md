<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa55b0b46a8c -->

# Registry::load

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load(std::string_view source_type, std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load(std::string_view source_type, std::string_view filepath, const pluss::loader::Config& config)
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

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Pick the format by name.

<!-- example: scribble/reference/registry/load_1.cpp -->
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
  std::cout << Registry::load("csv", "registry_demo.csv") << "\n";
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

Settings through a config.

<!-- example: scribble/reference/registry/load_2.cpp -->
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
  std::cout << Registry::load("csv", "registry_demo.csv", pluss::loader::config_from({{"ncases", 2}})) << "\n";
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

### Example 3

Other formats work the same way.

<!-- example: scribble/reference/registry/load_3.cpp -->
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
  std::cout << Registry::load("json", "registry_demo.json") << "\n";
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

### Example 4

An error: the format name must be one that is known.

<!-- example: scribble/reference/registry/load_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load("xyz", "registry_demo.csv") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load: Registry::load: unsupported source type 'xyz'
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
