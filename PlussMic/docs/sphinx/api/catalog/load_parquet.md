<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d68e2d55f873 -->

# Catalog::load_parquet

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::load_parquet(std::string_view filepath)
static pluss::kindle::Catalog pluss::kindle::Catalog::load_parquet(std::string_view filepath, const pluss::loader::Config& config)
```

## What It Does

Reads a Parquet file into a catalog, keeping each key's type.

## Parameters

| Parameter | Meaning |
|---|---|
| `filepath` | The file to read. |
| `config / options` | Reader settings: `pluss::loader::config_from({...})`, or for CSV `pluss::loader::ReadCsvOptions`. Common settings are `ncases` (read only the first rows). |

## Returns

A new `Catalog` with one key per column.

## Errors

Raises `pluss::Error` when the file cannot be opened or read.

## Practical Examples

### Example 1

Load a file written by `save_parquet`.

<!-- example: kindle/reference/catalog/load_parquet_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  data.save_parquet("catalog_demo.parquet");
  std::cout << Catalog::load_parquet("catalog_demo.parquet") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Keys of different lengths come back with their own lengths.

<!-- example: kindle/reference/catalog/load_parquet_2.cpp -->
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
  data.save_parquet("catalog_ragged.parquet");
  std::cout << Catalog::load_parquet("catalog_ragged.parquet") << "\n";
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
visits                   | Series       | Series[int64]    | 2       | [10, 20]                                         
========================================================================================================================
```
<!-- /example -->

### Example 3

The element type is kept: float64 stays float64.

<!-- example: kindle/reference/catalog/load_parquet_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.5, 2.5}))},
      {"b", Stream(pluss::make_series({1.0, 2.0}))},
  });
  data.save_parquet("catalog_types.parquet");
  std::cout << Catalog::load_parquet("catalog_types.parquet").dtypes() << "\n";
  return 0;
}
```

Output

```text
a  Series<float64>
b  Series<float64>
ptype: Note
```
<!-- /example -->

### Example 4

An error: the file must exist.

<!-- example: kindle/reference/catalog/load_parquet_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::load_parquet("missing.parquet") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "load_parquet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
load_parquet: Catalog::load_parquet: unable to open file 'missing.parquet'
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
