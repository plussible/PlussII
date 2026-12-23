<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a36cb62f1888 -->

# Registry::load_streams

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::load_streams(std::string_view directory)
```

## What It Does

Reads a folder written by `save_streams`: one track for each file.

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to read. |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Read a folder written by `save_streams`.

<!-- example: scribble/reference/registry/load_streams_1.cpp -->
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

A folder saved as `csv`.

<!-- example: scribble/reference/registry/load_streams_2.cpp -->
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

An error: the folder must exist.

<!-- example: scribble/reference/registry/load_streams_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::load_streams("missing_folder") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_streams: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_streams: Registry::load_streams: no slots.csv in 'missing_folder'
```
<!-- /example -->

## See Also

- [`save_streams`](save_streams.md): write the folder

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_parquet.html">
    <span class="label">Previous</span>
    <span class="title">load_parquet</span>
  </a>
  <a class="next-link" href="load_txt.html">
    <span class="label">Next</span>
    <span class="title">load_txt</span>
  </a>
</div>
