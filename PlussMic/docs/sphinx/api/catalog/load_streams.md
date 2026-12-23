<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9ca0f51a9beb -->

# Catalog::load_streams

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_streams(std::string_view directory)
```

## What It Does

Reads a folder written by `save_streams`: one key for each file.

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to read. |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Read a folder written by `save_streams`.

<!-- example: kindle/reference/catalog/load_streams_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  data.save_streams("catalog_streams");
  std::cout << Catalog::load_streams("catalog_streams") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[float64]  | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

A folder saved as `csv`.

<!-- example: kindle/reference/catalog/load_streams_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  data.save_streams("catalog_streams_csv", "csv");
  std::cout << Catalog::load_streams("catalog_streams_csv") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[int64]    | 4       | [3, 1, 4, 2]                                     
visits                   | Series       | Series[int64]    | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: the folder must exist.

<!-- example: kindle/reference/catalog/load_streams_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_streams("missing_folder") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_streams: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_streams: Catalog::load_streams: no streams.csv in 'missing_folder'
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
