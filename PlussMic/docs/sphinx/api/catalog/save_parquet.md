<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a7860dd7ec8c -->

# Catalog::save_parquet

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::save_parquet(std::string_view filename) const
void pluss::kindle::Catalog::save_parquet(std::string_view filename, const pluss::loader::Config& config) const
```

## What It Does

Writes the catalog to a Parquet file, which keeps each key's type.

## Parameters

| Parameter | Meaning |
|---|---|
| `filename` | The file to write; an existing file is replaced. |
| `config` | Writer settings as `pluss::loader::config_from`; without them the defaults. |

## Returns

Nothing; the file is written.

## Errors

Raises `pluss::Error` when the catalog was declared without a value or the file cannot be written.

## Practical Examples

### Example 1

Save a catalog, then read it back.

<!-- example: kindle/reference/catalog/save_parquet_1.cpp -->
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

Keys of different lengths are saved with their own lengths.

<!-- example: kindle/reference/catalog/save_parquet_2.cpp -->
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

The element type is kept as it was: whole-valued decimal data stays float64, where a CSV would read it back as int64.

<!-- example: kindle/reference/catalog/save_parquet_3.cpp -->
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

An error: a catalog declared without a value cannot be saved.

<!-- example: kindle/reference/catalog/save_parquet_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_parquet("catalog_none.parquet");
  } catch (const pluss::Error& e) {
    std::cout << "save_parquet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_parquet: Catalog::save_parquet: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
