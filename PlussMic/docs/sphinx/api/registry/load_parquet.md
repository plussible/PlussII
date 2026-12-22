<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa2dd9243c0e -->

# Registry::load_parquet

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_parquet(std::string_view filepath)
static pluss::scribble::Registry pluss::scribble::Registry::load_parquet(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a Parquet file into a registry, keeping each track's type.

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

Load a file written by `save_parquet`.

<!-- example: scribble/reference/registry/load_parquet_1.cpp -->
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
  data.save_parquet("registry_demo.parquet");
  std::cout << Registry::load_parquet("registry_demo.parquet") << "\n";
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

<!-- example: scribble/reference/registry/load_parquet_2.cpp -->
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
  data.save_parquet("registry_ragged.parquet");
  std::cout << Registry::load_parquet("registry_ragged.parquet") << "\n";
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

The element type is kept: float64 stays float64.

<!-- example: scribble/reference/registry/load_parquet_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.5, 2.5}))},
      {"b", Slot(pluss::make_series({1.0, 2.0}))},
  });
  data.save_parquet("registry_types.parquet");
  std::cout << Registry::load_parquet("registry_types.parquet").dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<float64>
1  Series<int64>
ptype: Note
```
<!-- /example -->

### Example 4

An error: the file must exist.

<!-- example: scribble/reference/registry/load_parquet_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_parquet("missing.parquet") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_parquet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_parquet: Registry::load_parquet: file not found 'missing.parquet'
```
<!-- /example -->

## See Also

- [`save_parquet`](save_parquet.md): write the same format
- [`load`](load.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_labeled.html">
    <span class="label">Previous</span>
    <span class="title">load_labeled</span>
  </a>
  <a class="next-link" href="load_streams.html">
    <span class="label">Next</span>
    <span class="title">load_streams</span>
  </a>
</div>
