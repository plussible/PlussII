<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9273d4f24de0 -->

# Catalog::save_streams

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
void pluss::kindle::Catalog::save_streams(std::string_view directory, std::string_view store_kind = "parquet") const
```

## What It Does

Saves every key to a file of its own in a folder, so keys of different lengths are kept as they are and a key can be read alone.

## Parameters

| Parameter | Meaning |
|---|---|
| `directory` | The folder to write; it is created when missing. |
| `store_kind` | The file format for each key; default `parquet`. |

## Returns

Nothing; the folder is written.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Each key is saved to its own file in a folder.

<!-- example: kindle/reference/catalog/save_streams_1.cpp -->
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

The file format can be chosen: `csv` instead of the default `parquet`.

<!-- example: kindle/reference/catalog/save_streams_2.cpp -->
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

The element type is kept with the default `parquet`: float64 stays float64.

<!-- example: kindle/reference/catalog/save_streams_3.cpp -->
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
  data.save_streams("catalog_streams");
  std::cout << Catalog::load_streams("catalog_streams").dtypes() << "\n";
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

<!-- example: kindle/reference/catalog/save_streams_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    data.save_streams("catalog_streams_none");
  } catch (const pluss::Error& e) {
    std::cout << "save_streams: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_streams: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`load_streams`](load_streams.md): read the folder
- [`save_parquet`](save_parquet.md): one file for all keys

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
