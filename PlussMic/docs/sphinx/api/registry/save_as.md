<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e960a909b7a3 -->

# Registry::save_as

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::save_as(std::string_view target_type, std::string_view filepath, const pluss::loader::Config& config = {}) const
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

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Write by format name.

<!-- example: scribble/reference/registry/save_as_1.cpp -->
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
  data.save_as("csv", "registry_demo.csv");
  std::cout << Registry::load_csv("registry_demo.csv") << "\n";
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

Settings through a config.

<!-- example: scribble/reference/registry/save_as_2.cpp -->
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
  data.save_as("csv", "registry_demo.csv", pluss::loader::config_from({}));
  std::cout << Registry::load_csv("registry_demo.csv") << "\n";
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

### Example 3

Other formats.

<!-- example: scribble/reference/registry/save_as_3.cpp -->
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
  data.save_as("json", "registry_demo.json");
  std::cout << Registry::load_json("registry_demo.json") << "\n";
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

An error: the format name must be one that is known.

<!-- example: scribble/reference/registry/save_as_4.cpp -->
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
  try {
    data.save_as("xyz", "registry_demo.xyz");
  } catch (const pluss::Error& e) {
    std::cout << "save_as: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_as: loader::save_as: unsupported target type 'xyz'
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
