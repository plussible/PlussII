<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a88cc3922cda -->

# DataFrame::save_parquet

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
void DataFrame::save_parquet(std::string_view filepath) const
void DataFrame::save_parquet(std::string_view filepath, const pluss::loader::Config& config) const
void DataFrame::save_parquet(std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries) const
```

## What It Does

Writes the frame to a Parquet file via Apache Arrow's Parquet C++ library —
compact, columnar, typed storage, the write-side counterpart to
[`load_parquet()`](load_parquet.md).

```{important} Requires an Arrow + Parquet C++ build
Like `load_parquet()`, `save_parquet()` throws *"built without parquet-cpp support"*
if PlussMic was compiled without the optional `PLUSSMIC_HAS_PARQUET_CPP` dependency.
```

- Requires PlussMic to have been built with Arrow + Parquet C++ support, exactly like
  [`load_parquet()`](load_parquet.md); otherwise every call throws immediately.
- `addcases`/`caselabel` follow the same convention as
  [`save_csv()`](save_csv.md)'s `add_cases`/`case_label` and
  [`save_excel()`](save_excel.md)'s equivalent fields.
- Values are written using Arrow's own Parquet type mapping from PlussMic's inferred
  `Series`/`Note` dtypes — but recall from [`load_parquet()`](load_parquet.md) that
  reading the file back re-infers types from stringified values rather than trusting
  the Parquet schema directly, so a save/load round trip is not guaranteed to preserve
  the exact original precision (for example, a narrower integer width).

## Parameters

**filepath** (`std::string_view`)

Destination Parquet file path.

**config** (`const pluss::loader::Config&`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`)

Recognized keys:

- **`addcases`** / **`cases`** / **`case`** / **`index`** (`bool`, default `false`):
  export the case axis as its own column, matching
  [`save_csv()`](save_csv.md)'s `add_cases` convention.
- **`caselabel`** / **`indexlabel`** / **`case_feature`** (`std::string`): column
  name for the exported case-axis column when the flag above is enabled.

## Returns

`void`
    Performs the write and returns nothing.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Save with the plain filepath-only overload — no case-axis column.

<!-- example: table/reference/dataframe/save_parquet_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });

  orders.save_parquet("orders_out.parquet");
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    city    units
--------------------------
0    | 101   Accra   2    
1    | 102   Tema    1    
2    | 103   Kumasi  4    
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Export the case axis as its own named column.

<!-- example: table/reference/dataframe/save_parquet_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_with_case.parquet");
    file << "| case_id | id  | city   | units |\n";
    file << "| 0       | 101 | Accra  | 2     |\n";
    file << "| 1       | 102 | Tema   | 1     |\n";
    file << "| 2       | 103 | Kumasi | 4     |\n";
  }
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_parquet("orders_with_case.parquet", {
      {"addcases", true},
      {"caselabel", std::string("case_id")},
  });
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    city    units
--------------------------
0    | 101   Accra   2    
1    | 102   Tema    1    
2    | 103   Kumasi  4    
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/save_parquet_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  DataFrame bad;
  try {
    bad.save_parquet("orders_out.parquet");
  } catch (const pluss::Error& e) {
    std::cout << "save_parquet: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_parquet: loader::save_parquet: frame is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`DataFrame::load_parquet`](load_parquet.md): the read-side counterpart, including
  the schema-discarding re-inference behavior worth knowing about before round-tripping.
- [`DataFrame::save_csv`](save_csv.md): the analogous CSV writer and the fuller
  explanation of the `add_cases`/`case_label` convention shared across writers.
- [`DataFrame::save_as`](save_as.md): the format-switched entry point that can
  dispatch to `save_parquet()` via `target_type = "parquet"`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_json.html">
    <span class="label">Previous</span>
    <span class="title">save_json</span>
  </a>
  <a class="next-link" href="save_txt.html">
    <span class="label">Next</span>
    <span class="title">save_txt</span>
  </a>
</div>

