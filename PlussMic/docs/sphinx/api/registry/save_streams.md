<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9273d4f24de0 -->

# Registry::save_streams

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
void pluss::scribble::Registry::save_streams(std::string_view directory, std::string_view store_kind = "parquet") const
```

## What It Does

Saves every track to a file of its own in a folder, so tracks of different lengths are kept as they are and a track can be read alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to write; it is created when missing. |
| `store_kind` | The file format for each track; default `parquet`. |

## Returns

Nothing; the folder is written.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Each track is saved to its own file in a folder.

<!-- example: scribble/reference/registry/save_streams_1.cpp -->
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
  data.save_streams("registry_streams");
  std::cout << Registry::load_streams("registry_streams") << "\n";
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

### Example 2

The file format can be chosen: `csv` instead of the default `parquet`.

<!-- example: scribble/reference/registry/save_streams_2.cpp -->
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
  data.save_streams("registry_streams_csv", "csv");
  std::cout << Registry::load_streams("registry_streams_csv") << "\n";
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

The element type is kept with the default `parquet`: float64 stays float64.

<!-- example: scribble/reference/registry/save_streams_3.cpp -->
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
  data.save_streams("registry_streams");
  std::cout << Registry::load_streams("registry_streams").dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<float64>
1  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 4

An error: a registry declared without a value cannot be saved.

<!-- example: scribble/reference/registry/save_streams_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  try {
    data.save_streams("registry_streams_none");
  } catch (const pluss::Error& e) {
    std::cout << "save_streams: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_streams: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`load_streams`](load_streams.md): read the folder
- [`save_parquet`](save_parquet.md): one file for all tracks

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_parquet.html">
    <span class="label">Previous</span>
    <span class="title">save_parquet</span>
  </a>
  <a class="next-link" href="save_txt.html">
    <span class="label">Next</span>
    <span class="title">save_txt</span>
  </a>
</div>
