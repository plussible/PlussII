<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 782815345eb0 -->

# ContingencyTable::facet

[Back to ContingencyTable API Reference](../../dataframe_contingency_accessor_api_reference)

## Signature

```cpp
Atlas ContingencyTable::facet() const
Atlas ContingencyTable::facet(const DataFrame::ContingencyOptions& options) const
Atlas ContingencyTable::facet(std::initializer_list<std::string_view> row_dims,
                              std::initializer_list<std::string_view> column_dims) const
Atlas ContingencyTable::facet(std::initializer_list<std::string_view> row_dims,
                              std::initializer_list<std::string_view> column_dims,
                              const DataFrame::ContingencyOptions& options) const
Atlas ContingencyTable::facet(pluss::RangeView<std::string_view> row_dims,
                              pluss::RangeView<std::string_view> column_dims) const
Atlas ContingencyTable::facet(pluss::RangeView<std::string_view> row_dims,
                              pluss::RangeView<std::string_view> column_dims,
                              const DataFrame::ContingencyOptions& options) const
```

## What It Does

Renders several 2D tables instead of flattening the remaining dimensions onto
the column side.

`facet(...)` is the alternative to `to_frame(...)` when one very wide flattened table
would be harder to read than a small atlas of separate tables.

- Any retained dimension not assigned to `row_dims` or `column_dims` becomes part of
  the facet axis.
- If no leftover dimensions remain, `facet(...)` still returns an `Atlas`, but with a
  single frame.
- Duplicate row dimensions are rejected.
- Duplicate facet-column dimensions are rejected.
- A dimension cannot be named on both the row side and the facet-column side.

## Parameters

**row_dims**

Dimensions that should form the row-key side inside each facet frame.

**column_dims**

Dimensions that should form the column side inside each facet frame.

**options**

The same render-time `ContingencyOptions` used by `to_frame(...)`, especially
`totals`, `separator`, and `null_label`.

## Returns

`Atlas`
    One `DataFrame` per leftover facet combination.

## Practical Examples

### Example 1

Keep `weekend` as the facet dimension instead of flattening it into the column labels.

<!-- example: table/reference/dataframe_contingency/facet_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });

  auto facets = df.contingency({"city", "channel", "weekend"})
                   .facet({"city"}, {"channel"});
  std::cout << facets; std::cout << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 2 each
features      | 3 each
feature names | the same in every frame
ptypes        | Series × 4, Note × 2
depth labels  | Note: weekend=no to weekend=yes
========================================================================================================================
```
<!-- /example -->

### Example 2

Inspect the facet axis directly when you care about the slices rather than the pretty printed atlas.

<!-- example: table/reference/dataframe_contingency/facet_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"A", "A", "B", "B", "B"}))},
      {"channel", Shelf(pluss::make_note({"Cash", "Card", "Cash", "Cash", "Card"}))},
      {"weekend", Shelf(pluss::make_note({"no", "no", "no", "yes", "yes"}))},
  });
  auto facets = df.contingency({"city", "channel", "weekend"})
                   .facet({"city"}, {"channel"});

  std::cout << facets.depth() << "\n";
  for (auto label : facets.axis0_labels()->as_note().vector()) {
    std::cout << label << "\n";
  }
  return 0;
}
```

Output

```text
2
weekend=no
weekend=yes
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_contingency/facet_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"city", Shelf(pluss::make_note({"B", "B", "B", "A", "A"}))},
      {"channel", Shelf(pluss::make_note({"Card", "Cash", "Cash", "Card", "Cash"}))},
      {"weekend", Shelf(pluss::make_note({"yes", "yes", "no", "no", "no"}))},
  });

  auto facets = df.contingency({"city", "channel", "weekend"})
                   .facet({"city"}, {"channel"});
  std::cout << facets; std::cout << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
Atlas
------------------------------------------------------------------------------------------------------------------------
fact          | value
------------------------------------------------------------------------------------------------------------------------
depth         | 2 frames
cases         | 2 each
features      | 3 each
feature names | the same in every frame
ptypes        | Series × 4, Note × 2
depth labels  | Note: weekend=no to weekend=yes
========================================================================================================================
```
<!-- /example -->

## See Also




