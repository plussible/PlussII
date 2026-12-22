<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 624d39e09431 -->

# Registry::load_txt

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_txt(std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load_txt(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a delimited text file into a registry.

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

Load a file written by `save_txt`.

<!-- example: scribble/reference/registry/load_txt_1.cpp -->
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
  data.save_txt("registry_demo.txt");
  std::cout << Registry::load_txt("registry_demo.txt") << "\n";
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

<!-- example: scribble/reference/registry/load_txt_2.cpp -->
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
  data.save_txt("registry_ragged.txt");
  std::cout << Registry::load_txt("registry_ragged.txt") << "\n";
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

<!-- example: scribble/reference/registry/load_txt_3.cpp -->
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
  data.save_txt("registry_states.txt");
  std::cout << Registry::load_txt("registry_states.txt", pluss::loader::config_from({{"ncases", 2}})) << "\n";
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

<!-- example: scribble/reference/registry/load_txt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_txt("missing.txt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_txt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_txt: loader::read_txt_raw_batch: failed to open file 'missing.txt'
```
<!-- /example -->

## See Also

- [`save_txt`](save_txt.md): write the same format
- [`load`](load.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_streams.html">
    <span class="label">Previous</span>
    <span class="title">load_streams</span>
  </a>
  <a class="next-link" href="log.html">
    <span class="label">Next</span>
    <span class="title">log</span>
  </a>
</div>
