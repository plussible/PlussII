# `pluss::ai::classic::CategoryMap`

`CategoryMap` is the fitted code table behind a `Factorize`-encoded column: a
list of the distinct category strings, in the order they were assigned
integer codes. `CategoryMaps` (plural) is
`std::unordered_map<std::string, CategoryMap>` — one `CategoryMap` per
factorized column, keyed by column name — the type
[`feature_batch_from_dataframe`](feature_batch_from_dataframe.md) /
[`labeled_batch_from_dataframe`](labeled_batch_from_dataframe.md) fill via
`fitted_categories_out` and read back via `existing_categories`.

## Signature

`CategoryMap` has one public field, `categories` (see `## State` below), and
no methods. `CategoryMaps` is the alias every consuming call actually
mentions:

```cpp
using classic::CategoryMaps = std::unordered_map<std::string, classic::CategoryMap>;
```

## Construction

You do not build a `CategoryMap` directly in ordinary code — it is produced
by `feature_batch_from_dataframe` / `labeled_batch_from_dataframe` fitting a
`Factorize` column, and written into the `CategoryMaps` you pass as
`fitted_categories_out`. Read it, store it (alongside the trained estimator,
typically — it is part of what makes the fitted artifact reusable), and pass
it back in as `existing_categories` on every later call over the same column.

## State

`categories` — `std::vector<std::string>`
: The category strings, index-ordered: `categories[i]` is the string that was
  assigned integer code `i` (0-indexed) when this map was fit. The reserved
  "category not seen at inference time" code (relevant under
  `UnknownCategoryPolicy::MissingBucket`) is `categories.size()` — one past
  the last real entry — not a sentinel stored inside the vector itself.

## Methods

None — `CategoryMap` is a single public field, read directly. There is no
lookup method; going from a code back to its string is `categories.at(code)`,
and going from a string to its code is a linear search (`CategoryMap` is
built for lookup at fit time, not for repeated string-to-code queries — the
`Factorize` column-resolution path that consults it already knows the
mapping internally and does not go through this type to do so).

## Practical Example

Fitting a `Factorize` column, reading its `CategoryMap` back, and confirming
`categories.size()` is the reserved unknown-category code.

```cpp
#include <pluss/pluss.h>
#include <pluss/ai/ml.h>

#include <iostream>

int main() {
  namespace cls = pluss::ai::classic;
  using pluss::table::DataFrame;
  using pluss::table::Shelf;
  const pluss::Config f64 =
      pluss::Config{}.with_dtype(pluss::ScalarType::Float64).with_platform(pluss::pCPU);

  const DataFrame frame({
      {"income", Shelf(pluss::make_series({1.0, 1.5, 2.0, 2.5}, {4}, f64))},
      {"region", Shelf(pluss::make_note({"north", "south", "east", "south"}))},
  });

  cls::DataFrameBatchOptions options{};
  options.feature_names = {"income", "region"};
  options.note_policy = cls::DataNotePolicy::Factorize;

  cls::CategoryMaps fitted{};
  cls::feature_batch_from_dataframe(frame, options, nullptr, &fitted);

  const cls::CategoryMap& region_map = fitted.at("region");
  std::cout << "region categories, code -> string:\n";
  for (std::size_t code = 0; code < region_map.categories.size(); ++code) {
    std::cout << "  " << code << " -> " << region_map.categories[code] << "\n";
  }
  std::cout << "reserved unknown-category code = " << region_map.categories.size() << "\n";
  std::cout << "'region' present in fitted map = " << std::boolalpha
            << (fitted.find("region") != fitted.end()) << "\n";
  std::cout << "'income' present in fitted map = " << (fitted.find("income") != fitted.end())
            << "  (only Factorize columns are captured)\n";

  return 0;
}
```

Output

```text
region categories, code -> string:
  0 -> east
  1 -> north
  2 -> south
reserved unknown-category code = 3
'region' present in fitted map = true
'income' present in fitted map = false  (only Factorize columns are captured)
```

## Changelog

- **0.1** — `categories`, index-ordered code table.

## See Also

- [`feature_batch_from_dataframe`](feature_batch_from_dataframe.md#example-2) —
  the fit/reuse round trip that produces and consumes `CategoryMaps`.
- [`DataFrameBatchOptions`](DataFrameBatchOptions.md) — `note_policy =
  Factorize` and `factorize_unknown_categorical`.

<!-- apiref:toctree:start -->

<!-- apiref:toctree:end -->
