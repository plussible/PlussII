<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d94571dd355b -->

# DataFrame::load_json

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
static DataFrame load_json(std::string_view filepath)
static DataFrame load_json(std::string_view filepath, const pluss::loader::Config& config)
static DataFrame load_json(std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries)
```

## What It Does

`DataFrame`'s static constructor for JSON files. The parser auto-detects one of two
layouts based on the JSON root's shape:

- **Records** (a JSON array of objects, one object per row) — the more common shape,
  and the one [`save_json()`](save_json.md) writes by default.
- **Split** (a single JSON object with a `"columns"` array and a parallel `"data"`
  array of row arrays) — a more compact alternative layout, also produced by
  [`save_json()`](save_json.md) when asked for `orient = "split"`.

```{important} Values are re-inferred the same way load_csv() infers them
Even though JSON natively distinguishes numbers, strings, and booleans, `load_json()`
converts every cell to its string form internally and re-runs it through the exact
same numeric/text type-inference engine [`load_csv()`](load_csv.md) uses — it does
not trust JSON's own value tags directly. In practice this rarely matters (a JSON
number reads back as a `Series`, a JSON string as a `Note`), but it means the same
edge cases that affect `load_csv()`'s inference (a column that's "mostly numbers plus
one stray string" falling back to `Note`) apply here too, even though the source file
had unambiguous per-value JSON types.
```

- Type inference happens the same way it does for [`load_csv()`](load_csv.md) — from
  each column's string-converted values, not from JSON's own type tags. See the
  caution above.
- A JSON root that is neither an array of objects nor a `{"columns", "data"}` object
  fails to parse.
- Empty/`null` JSON values become missing cells, matching `load_csv()`'s empty-cell
  behavior.

## Parameters

**filepath** (`std::string_view`)

Path to the JSON file to read.

**config** (`const pluss::loader::Config&`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`)

A reusable or inline settings scribble, recognizing the same general-purpose keys
(`ncases`, `usefeats`, `case`, and so on) as [`load_csv()`](load_csv.md)'s `Config`
overload — the layout (records vs. split) is detected automatically from the file
itself and is not a setting you choose.

## Returns

`DataFrame`
    A new, fully typed frame, with the same numeric/text type inference behavior as
    [`load_csv()`](load_csv.md).

## Errors

Raises `pluss::Error` when the file does not exist or cannot be read as this format.

## Practical Examples

### Example 1

Load a records-style JSON file (an array of row objects).

<!-- example: table/reference/dataframe/load_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders.json");
    file << "[\n";
    file << "  {\"id\": 101, \"city\": \"Accra\", \"units\": 2},\n";
    file << "  {\"id\": 102, \"city\": \"Tema\", \"units\": 1},\n";
    file << "  {\"id\": 103, \"city\": \"Kumasi\", \"units\": 4}\n";
    file << "]\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame::load_json("orders.json");
  std::cout << orders; std::cout << "\n";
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

Load a split-style JSON file (columns and row-data kept separately).

<!-- example: table/reference/dataframe/load_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_split.json");
    file << "{\n";
    file << "  \"columns\": [\"id\", \"city\", \"units\"],\n";
    file << "  \"data\": [\n";
    file << "    [101, \"Accra\", 2],\n";
    file << "    [102, \"Tema\", 1],\n";
    file << "    [103, \"Kumasi\", 4]\n";
    file << "  ]\n";
    file << "}\n";
  }
  auto orders_split = DataFrame::load_json("orders_split.json");
  std::cout << orders_split; std::cout << "\n";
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

An error: the file does not exist.

<!-- example: table/reference/dataframe/load_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto frame = DataFrame::load_json("missing.json");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
loader::read_json_raw_batch: failed to open file 'missing.json'
```
<!-- /example -->

## See Also

- [`DataFrame::save_json`](save_json.md): the write-side counterpart, including the
  `orient` setting that controls which of these two layouts (plus a third,
  column-oriented layout) gets written.
- [`DataFrame::load_csv`](load_csv.md): the fuller explanation of the shared
  type-inference engine.
- [`DataFrame::load`](load.md): the format-switched entry point that can dispatch to
  `load_json()` via `source_type = "json"`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_excel.html">
    <span class="label">Previous</span>
    <span class="title">load_excel</span>
  </a>
  <a class="next-link" href="load_parquet.html">
    <span class="label">Next</span>
    <span class="title">load_parquet</span>
  </a>
</div>

