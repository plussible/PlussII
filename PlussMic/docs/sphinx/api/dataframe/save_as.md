<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e61c84cb74d1 -->

# DataFrame::save_as

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
void DataFrame::save_as(std::string_view target_type, std::string_view filepath, const pluss::loader::Config& config = {}) const
void DataFrame::save_as(std::string_view target_type, std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries) const
```

## What It Does

A single format-switched write entry point: `target_type` picks which dedicated
writer actually runs, so `save_as("csv", ...)` behaves exactly like calling
[`save_csv()`](save_csv.md) with the same `config`, `save_as("json", ...)` like
[`save_json()`](save_json.md), and so on. `target_type` is matched
case-insensitively against `"csv"`, `"excel"`/`"xlsx"`, `"txt"`/`"text"`, `"json"`,
and `"parquet"` — the exact same set of format names [`load()`](load.md) recognizes
on the read side, and every one of them is supported through this dispatcher (unlike
`load()`, whose non-`Config` overloads only cover `"csv"`/`"txt"`/`"text"`; `save_as()`
has no such asymmetry — every format is reachable regardless of how `config` is
supplied).

Useful when the destination format is only known at runtime (for example, chosen from
a file extension or a user-facing dropdown) rather than hardcoded at the call site.

- `target_type` matching is case-insensitive, and `"excel"`/`"xlsx"` and `"txt"`/`"text"`
  are accepted as interchangeable spellings — the same aliasing
  [`load()`](load.md) and [`DataFrame::load(source_type, ...)`](load.md) use.
- Unlike `load()`'s `ReadCsvOptions`/positional overloads (which only support
  `"csv"`/`"txt"`/`"text"` and throw for the other three formats), `save_as()` has no
  such gap — every `config`/`config_entries` overload reaches all five formats.
- An unrecognized `target_type` throws immediately, before any file I/O is attempted.
- `save_as()` cannot write a multi-sheet Excel workbook — like
  [`save_excel()`](save_excel.md), it writes exactly one sheet per call.

## Parameters

**target_type** (`std::string_view`)

Format selector: `"csv"`, `"excel"`/`"xlsx"`, `"txt"`/`"text"`, `"json"`, or
`"parquet"`, matched case-insensitively. Any other value throws
`PLUSS_FAIL("DataFrame::save_as: unsupported target type ...")`.

**filepath** (`std::string_view`)

Destination file path.

**config** (`const pluss::loader::Config&`, default `{}`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`)

Forwarded as-is to whichever dedicated writer `target_type` selects — the recognized
keys are exactly that writer's own `Config` keys (see
[`save_csv()`](save_csv.md), [`save_excel()`](save_excel.md),
[`save_json()`](save_json.md), or [`save_parquet()`](save_parquet.md) for the
per-format key lists).

## Returns

`void`
    Performs the write and returns nothing.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Pick the format at runtime, dispatching to `save_json()` under the hood.

<!-- example: table/reference/dataframe/save_as_1.cpp -->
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

  std::string_view fmt = "json";
  orders.save_as(fmt, "orders_out.json");
  std::cout << fmt << "\n";
  return 0;
}
```

Output

```text
json
```
<!-- /example -->

### Example 2

Forward format-specific config keys through unchanged — here, `orient` and `pretty` reach `save_json()` exactly as if called directly.

<!-- example: table/reference/dataframe/save_as_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_compact.json");
    file << "{\"id\":[101,102,103],\"city\":[\"Accra\",\"Tema\",\"Kumasi\"],\"units\":[2,1,4]}\n";
  }
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_as("json", "orders_compact.json", {
      {"orient", std::string("columns")},
      {"pretty", false},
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

Switch `target_type` to `"csv"` — same `config` object shape, different destination format and file.

<!-- example: table/reference/dataframe/save_as_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <fstream>
#include <iostream>

int main() {
  using namespace pluss::table;
  {
    std::ofstream file("orders_out.csv");
    file << "id,city,units\n";
    file << "101,Accra,2\n";
    file << "102,Tema,1\n";
    file << "103,Kumasi,4\n";
  }
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  orders.save_as("csv", "orders_out.csv");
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

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/save_as_4.cpp -->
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

  std::string_view fmt = "json";
  DataFrame bad;
  try {
    bad.save_as(fmt, "orders_out.json");
  } catch (const pluss::Error& e) {
    std::cout << "save_as: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
save_as: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::load`](load.md): the read-side counterpart, including the
  overload-dependent format-support asymmetry that `save_as()` does not share.
- [`DataFrame::save_csv`](save_csv.md), [`save_excel`](save_excel.md),
  [`save_json`](save_json.md), [`save_parquet`](save_parquet.md),
  [`save_txt`](save_txt.md): the dedicated writers `save_as()` dispatches to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sample.html">
    <span class="label">Previous</span>
    <span class="title">sample</span>
  </a>
  <a class="next-link" href="save_csv.html">
    <span class="label">Next</span>
    <span class="title">save_csv</span>
  </a>
</div>

