<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d9aec3a4c0e0 -->

# Registry::save_parquet

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::save_parquet(std::string_view filepath) const
void pluss::scribble::Registry::save_parquet(std::string_view filepath, const pluss::loader::Config& config) const
```

## What It Does

Writes the registry to a Parquet file, which keeps each track's type.

## Parameters

| Parameter | Meaning |
|---|---|
| `filename` | The file to write; an existing file is replaced. |
| `config` | Writer settings as `pluss::loader::config_from`; without them the defaults. |

## Returns

Nothing; the file is written.

## Errors

Raises `pluss::Error` when the registry was declared without a value or the file cannot be written.

## Practical Examples

### Example 1

Save a registry, then read it back.

<!-- example: scribble/reference/registry/save_parquet_1.cpp -->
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

Tracks of different lengths are saved with their own lengths.

<!-- example: scribble/reference/registry/save_parquet_2.cpp -->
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

The element type is kept as it was: whole-valued decimal data stays float64, where a CSV would read it back as int64.

<!-- example: scribble/reference/registry/save_parquet_3.cpp -->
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

An error: a registry declared without a value cannot be saved.

<!-- example: scribble/reference/registry/save_parquet_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_parquet("registry_none.parquet");
  } catch (const pluss::Error& e) {
    std::cout << "save_parquet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_parquet: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`load_parquet`](load_parquet.md): read it back
- [`save_as`](save_as.md): choose the format by name

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_json.html">
    <span class="label">Previous</span>
    <span class="title">save_json</span>
  </a>
  <a class="next-link" href="save_streams.html">
    <span class="label">Next</span>
    <span class="title">save_streams</span>
  </a>
</div>
