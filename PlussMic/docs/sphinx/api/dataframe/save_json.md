<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5bdb10ad1975 -->

# DataFrame::save_json

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
void DataFrame::save_json(std::string_view filepath) const
void DataFrame::save_json(std::string_view filepath, const pluss::loader::Config& config) const
void DataFrame::save_json(std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries) const
```

## What It Does

Writes the frame to a JSON file, in one of three layouts controlled by the `orient`
config key:

- **`"records"`** (the default) — a JSON array of one object per case, each keyed by
  feature name. This is also the layout [`load_json()`](load_json.md) reads most
  naturally.
- **`"columns"`** — a single JSON object keyed by feature name, each value a JSON
  array of that feature's values across every case.
- **`"split"`** — a single JSON object with a `"columns"` array of feature names and a
  parallel `"data"` array of row arrays. This is the other layout
  [`load_json()`](load_json.md) recognizes on read.

Output is pretty-printed with a 2-space indent by default; set `pretty=false` for
compact, single-line output.

- `"records"` is both the default write orientation and one of the two layouts
  [`load_json()`](load_json.md) auto-detects on read; `"split"` is the other.
  `"columns"` is write-only — `load_json()` does not currently parse a bare
  column-keyed object back into a frame.
- Set `pretty=false` for compact output with no added whitespace, useful when file
  size matters more than human readability.
- `addcases`/`caselabel` follow the same convention as [`save_csv()`](save_csv.md)'s
  `add_cases`/`case_label` — export the case axis as its own field so a later
  reload can restore it.

## Parameters

**filepath** (`std::string_view`)

Destination file path.

**config** (`const pluss::loader::Config&`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`)

Recognized keys:

- **`orient`** (`std::string`, default `"records"`): `"records"`, `"columns"`, or
  `"split"` — see "What It Does" above.
- **`pretty`** (`bool`, default `true`): whether to add newlines and indentation.
  Passing an integer instead of a bool also works — any value greater than `0` is
  treated as `true`.
- **`indent`** / **`json_indent`** (integer, `1`-`8`, default `2`): number of spaces
  per indent level, when `pretty` is on.
- **`addcases`** / **`cases`** / **`case`** / **`index`** (`bool`, default `false`):
  export the case axis as its own field/column, the same convention
  [`save_csv()`](save_csv.md)'s `add_cases` uses.
- **`caselabel`** / **`indexlabel`** / **`case_feature`** (`std::string`): field name
  for the exported case-axis column when `addcases` is enabled.

## Returns

`void`
    Performs the write and returns nothing.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default `"records"` orientation.

<!-- example: table/reference/dataframe/save_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_records.json");
    file << "[\n";
    file << "  {\n";
    file << "    \"id\": 101,\n";
    file << "    \"city\": \"Accra\"\n";
    file << "  },\n";
    file << "  {\n";
    file << "    \"id\": 102,\n";
    file << "    \"city\": \"Tema\"\n";
    file << "  }\n";
    file << "]\n";
  }
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });

  orders.save_json("orders_records.json");
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
==================
     | id    city 
------------------
0    | 101   Accra
1    | 102   Tema 
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 2

The `"columns"` orientation.

<!-- example: table/reference/dataframe/save_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_columns.json");
    file << "{\n";
    file << "  \"id\": [101, 102],\n";
    file << "  \"city\": [\"Accra\", \"Tema\"]\n";
    file << "}\n";
  }
  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });
  orders.save_json("orders_columns.json", {{"orient", std::string("columns")}});
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
==================
     | id    city 
------------------
0    | 101   Accra
1    | 102   Tema 
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

The `"split"` orientation — the other layout [`load_json()`](load_json.md) can read back directly.

<!-- example: table/reference/dataframe/save_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_split.json");
    file << "{\n";
    file << "  \"columns\": [\"id\", \"city\"],\n";
    file << "  \"data\": [\n";
    file << "    [101, \"Accra\"],\n";
    file << "    [102, \"Tema\"]\n";
    file << "  ]\n";
    file << "}\n";
  }
  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });
  orders.save_json("orders_split.json", {{"orient", std::string("split")}});
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
==================
     | id    city 
------------------
0    | 101   Accra
1    | 102   Tema 
------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/save_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_columns.json");
    file << "{\n";
    file << "  \"id\": [101, 102],\n";
    file << "  \"city\": [\"Accra\", \"Tema\"]\n";
    file << "}\n";
  }
  auto orders = DataFrame({
      {"id",   pluss::make_series({101, 102})},
      {"city", pluss::make_note({"Accra", "Tema"})},
  });
  DataFrame bad;
  try {
    bad.save_json("orders_columns.json", {{"orient", std::string("columns")}});
  } catch (const pluss::Error& e) {
    std::cout << "save_json: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_json: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::load_json`](load_json.md): the read-side counterpart, including which
  of these layouts it can parse back.
- [`DataFrame::save_csv`](save_csv.md): the analogous CSV writer, sharing the
  `add_cases`/`case_label` convention.
- [`DataFrame::save_as`](save_as.md): the format-switched entry point that can
  dispatch to `save_json()` via `target_type = "json"`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="save_excel.html">
    <span class="label">Previous</span>
    <span class="title">save_excel</span>
  </a>
  <a class="next-link" href="save_parquet.html">
    <span class="label">Next</span>
    <span class="title">save_parquet</span>
  </a>
</div>

