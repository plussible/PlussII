<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1b13f6de74c4 -->

# DataFrame::load_excel

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
static DataFrame load_excel(std::string_view filepath)
static DataFrame load_excel(std::string_view filepath, const pluss::loader::Config& config)
static DataFrame load_excel(std::string_view filepath, const pluss::loader::ReadExcelOptions& options)
static DataFrame load_excel(std::string_view filepath, std::initializer_list<pluss::loader::ConfigEntry> config_entries)
static DataFrame load_excel(std::string_view filepath, std::string_view sheet_name, bool header = true)
static DataFrame load_excel(std::string_view filepath, std::int64_t sheet_index, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, std::nullptr_t, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, const std::vector<std::string>& sheet_names, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, std::initializer_list<std::string_view> sheet_names, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, pluss::RangeView<std::string_view> sheet_names, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, const std::vector<std::int64_t>& sheet_indices, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, std::initializer_list<std::int64_t> sheet_indices, bool header = true)
static pluss::loader::LoadResult load_excel(std::string_view filepath, pluss::RangeView<std::int64_t> sheet_indices, bool header = true)
```

## What It Does

`DataFrame`'s static constructor for Excel workbooks — the one loader in this family
with genuinely different *return types* depending on the overload, because a workbook
can hold more than one sheet:

- **Single sheet** (no sheet argument, or `sheet_name`/`sheet_index` named explicitly)
  — returns a plain `DataFrame`, exactly like every other loader.
- **Several sheets at once** (`nullptr` for "all sheets", or an explicit list of sheet
  names/indices) — returns a `pluss::loader::LoadResult`, a tagged scribble holding
  either a single frame or a whole `Workbook` (`std::vector<std::pair<std::string,
  DataFrame>>`) depending on which overload produced it.

- Requesting `sheet_name = "none"` on the single-sheet overload throws, redirecting
  you to the `nullptr` overload — `"none"` is not itself a magic value meaning "all
  sheets" for that particular overload.
- An empty `sheet_names`/`sheet_indices` list on the multi-sheet overloads behaves
  identically to the explicit `nullptr` (all-sheets) overload.
- When every sheet is read (the `nullptr` overload, or an empty list), a sheet with no rows is
  left out of the result, and the call fails only when no sheet has any. A sheet named or
  numbered in the call that has no rows still raises an error.
- A cell in a date or time number format keeps the serial number the workbook stores unless
  `ReadExcelOptions::read_dates` is true; then it arrives as a date.
- `header` applies uniformly to every sheet loaded in a single call — there is no way
  to set a different header mode per sheet within one multi-sheet call.
- Only `load_excel()` (among all the loaders in this family) can return
  `pluss::loader::LoadResult` — every other loader always returns a plain `DataFrame`.

## Parameters

**filepath** (`std::string_view`)

Path to the `.xlsx` workbook to read.

**sheet_name** (`std::string_view`, single-sheet overload)

The worksheet to load, by name. Passing the literal string `"none"` here is rejected
with a message redirecting you to the `nullptr` (all-sheets) overload instead — it's
not a valid way to request every sheet.

**sheet_index** (`std::int64_t`, single-sheet overload)

The worksheet to load, by zero-based position.

**header** (`bool`, default `true`)

Whether the sheet's first row holds feature names.

**sheet_names** (`const std::vector<std::string>&` / `std::initializer_list<std::string_view>` /
`pluss::RangeView<std::string_view>`, multi-sheet overload)

Worksheets to load together, by name. An **empty** list is equivalent to passing
`nullptr` — both load every sheet in the workbook.

**sheet_indices** (`const std::vector<std::int64_t>&` / `std::initializer_list<std::int64_t>` /
`pluss::RangeView<std::int64_t>`, multi-sheet overload)

Worksheets to load together, by zero-based position. Same empty-list-means-all-sheets
behavior as `sheet_names`.

**config** (`const pluss::loader::Config&`) / **config_entries**
(`std::initializer_list<pluss::loader::ConfigEntry>`) / **options**
(`const pluss::loader::ReadExcelOptions&`)

Equivalent settings expressed as a reusable config object, inline entries, or a typed
options — covering sheet selection, header row handling, and multi-row header
merging, for callers who want to configure everything in one object rather than a
chain of positional parameters.

**read_dates** (`bool`, field of `ReadExcelOptions`, default `false`)

Whether a cell whose number format shows a date or a time is read as a date. Off, the cell
is the serial number the file stores (days since 1899-12-30, or since 1904-01-01 in a
workbook that says so). On, it is a date, with the time of day when the serial has one.

## Returns

`DataFrame` (single-sheet overloads)
    One fully typed frame for the requested sheet.

`pluss::loader::LoadResult` (multi-sheet overloads)
    A tagged scribble: `.is_frame()`/`.is_workbook()` report which case applies,
    `.dataframe()` unwraps a single-frame result, `.workbook()` returns the full
    `std::vector<std::pair<std::string, DataFrame>>` for a multi-sheet result, and
    `.sheets("Name")` / `.sheet(i)` reach one sheet directly without
    unwrapping the whole vector yourself.

## Errors

Raises `pluss::Error` when the file does not exist or cannot be read as this format.

## Practical Examples

### Example 1

Load the default (first) sheet as a plain frame.

<!-- example: table/reference/dataframe/load_excel_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // A two-sheet workbook to read back: "Sheet1" (orders) and "Regions".
  auto first_sheet = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  auto second_sheet = DataFrame({
      {"id",     Shelf(pluss::make_series({201, 202}))},
      {"region", Shelf(pluss::make_note({"North", "South"}))},
  });
  pluss::loader::save_excel(pluss::loader::Workbook{{"Sheet1", first_sheet}, {"Regions", second_sheet}}, "workbook.xlsx");

  auto orders = DataFrame::load_excel("workbook.xlsx");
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

Load one named sheet explicitly.

<!-- example: table/reference/dataframe/load_excel_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto first_sheet = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  auto second_sheet = DataFrame({
      {"id",     Shelf(pluss::make_series({201, 202}))},
      {"region", Shelf(pluss::make_note({"North", "South"}))},
  });
  pluss::loader::save_excel(pluss::loader::Workbook{{"Sheet1", first_sheet}, {"Regions", second_sheet}}, "workbook.xlsx");

  auto regions = DataFrame::load_excel("workbook.xlsx", "Regions");
  std::cout << regions; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | id    region
-------------------
0    | 201   North 
1    | 202   South 
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

Load every sheet in the workbook at once.

<!-- example: table/reference/dataframe/load_excel_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto first_sheet = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  auto second_sheet = DataFrame({
      {"id",     Shelf(pluss::make_series({201, 202}))},
      {"region", Shelf(pluss::make_note({"North", "South"}))},
  });
  pluss::loader::save_excel(pluss::loader::Workbook{{"Sheet1", first_sheet}, {"Regions", second_sheet}}, "workbook.xlsx");

  auto all_sheets = DataFrame::load_excel("workbook.xlsx", nullptr);
  std::cout << std::boolalpha << all_sheets.is_workbook() << "\n";

  for (const auto& [name, frame] : all_sheets.workbook()) {
    std::cout << name << " -> [" << frame.ncases() << " cs x " << frame.nfeatures() << " feat]\n";
  }
  return 0;
}
```

Output

```text
true
Sheet1 -> [3 cs x 3 feat]
Regions -> [2 cs x 2 feat]
```
<!-- /example -->

### Example 4

Load a specific named subset of sheets — an empty list would have the same effect as Example 3's `nullptr`.

<!-- example: table/reference/dataframe/load_excel_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto first_sheet = DataFrame({
      {"id",    Shelf(pluss::make_series({101, 102, 103}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2, 1, 4}))},
  });
  auto second_sheet = DataFrame({
      {"id",     Shelf(pluss::make_series({201, 202}))},
      {"region", Shelf(pluss::make_note({"North", "South"}))},
  });
  pluss::loader::save_excel(pluss::loader::Workbook{{"Sheet1", first_sheet}, {"Regions", second_sheet}}, "workbook.xlsx");

  auto subset = DataFrame::load_excel("workbook.xlsx", std::vector<std::string>{"Regions"});
  std::cout << subset.sheets("Regions");
  return 0;
}
```

Output

```text
===================
     | id    region
-------------------
0    | 201   North 
1    | 202   South 
-------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: the file does not exist.

<!-- example: table/reference/dataframe/load_excel_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  try {
    auto frame = DataFrame::load_excel("missing.xlsx");
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
read_excel_raw_batch: failed to open workbook
```
<!-- /example -->

## See Also

- [`DataFrame::save_excel`](save_excel.md): the write-side counterpart.
- [`DataFrame::load_csv`](load_csv.md): the fuller explanation of the shared
  type-inference engine underlying every loader in this family.
- [`DataFrame::load`](load.md): the format-switched entry point — note it can only
  reach `load_excel()`'s single-frame overload, never the multi-sheet ones.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="load_csv.html">
    <span class="label">Previous</span>
    <span class="title">load_csv</span>
  </a>
  <a class="next-link" href="load_json.html">
    <span class="label">Next</span>
    <span class="title">load_json</span>
  </a>
</div>

