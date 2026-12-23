<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c932069d74cd -->

# DataFrame::duplicated

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::duplicated(bool keep_first = true, bool keep_last = false) const
```

## What It Does

Builds a `Bool` mask, one entry per case, marking which rows are duplicates of an
earlier or later row when compared across every feature currently on the frame. Rows
are grouped by the concatenated string value of every feature (missing cells compare
as a shared `"NULL"` placeholder, so two rows both missing the same feature are still
considered a match on that feature); any group with more than one row contributes
`true` entries according to `keep_first` / `keep_last`. This returns the mask itself —
for the frame with those rows already removed, see [`drop_duplicates()`](drop_duplicates.md).

`duplicated()` carries no feature selector of its own: it always compares using every
feature on the current frame as the composite key, so narrow first with
[`features()`](features.md) when only some features should define a "duplicate" — for
example `orders.features({"city", "product"}).duplicated()`, ignoring an `order_id`
column that is unique per row by design.

`keep_first` and `keep_last` cannot both be `true` at the same time — asking to keep
both the first and last occurrence exempt from `true` is ambiguous when a group has
three or more rows, so the two flags are mutually exclusive.

- `duplicated()`'s result is always named `"duplicated"` and labeled by case index,
  and prints like a small labeled `Series`, not like a row sliced from the source
  frame.
- Grouping is done by comparing string representations of every feature currently on
  the frame, so it works uniformly across numeric, `Note`, `Timeline`, and `TimeIndex`
  features in the same call.
- Missing cells compare as a shared placeholder, so two rows that are both missing the
  same feature can still be grouped as duplicates of each other on that basis.
- `keep_first = true` and `keep_last = true` together is a validation error.
- `duplicated()` has no feature selector of its own — narrow with
  [`features()`](features.md) first to compare on a subset of columns.

## Parameters

**keep_first** (`bool`, default `true`)

When `true`, the first row encountered in each duplicate group is left `false` (not
flagged), and every later row in that group is flagged `true`.

**keep_last** (`bool`, default `false`)

When `true`, the last row encountered in each duplicate group is left `false`, and
every earlier row in that group is flagged `true`. Cannot be combined with
`keep_first = true`.

When both `keep_first` and `keep_last` are `false`, **every** row in a duplicate group
is flagged `true` — including what would otherwise be the exempted first or last row —
useful when you want to identify entire duplicate groups rather than just the "extra"
occurrences.

## Returns

`Shelf`
    One `Bool` entry per case, labeled by case index and named `"duplicated"`,
    `true` wherever that row is considered a duplicate under the current
    `keep_first` / `keep_last` policy.

## Practical Examples

### Example 1

Flag every occurrence after the first one in each duplicate group — the default policy.

<!-- example: table/reference/dataframe/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Accra", "Kumasi", "Tema"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
  });

  auto dupes = orders.features({"city", "product"}).duplicated();
  std::cout << dupes; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
3  true
4  false
5  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 2

Use `keep_last = true` to exempt the *last* occurrence in each group instead of the first.

<!-- example: table/reference/dataframe/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Accra", "Kumasi", "Tema"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
  });
  auto dupes_keep_last = orders.features({"city", "product"}).duplicated(false, true);
  std::cout << dupes_keep_last; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
4  false
5  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

Pass `false` for both flags to mark every row in a duplicate group, including what would otherwise be the exempted first or last occurrence.

<!-- example: table/reference/dataframe/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Accra", "Tema", "Accra", "Kumasi", "Tema"}))},
      {"product",  Shelf(pluss::make_note({"Laptop", "Laptop", "Phone", "Laptop", "Laptop", "Phone"}))},
  });
  auto dupes_all = orders.features({"city", "product"}).duplicated(false, false);
  std::cout << dupes_all; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  true
4  false
5  true
Name: duplicated, ptype: Series
```
<!-- /example -->

## See Also

- [`DataFrame::drop_duplicates`](drop_duplicates.md): removes the flagged rows instead
  of just marking them, sharing the same `keep_first` / `keep_last` policy — and,
  unlike `duplicated()`, also accepts a `features` selector directly rather than
  requiring `.features(...)` narrowing first.
- [`DataFrame::repeated`](repeated.md): a convenience shorthand equivalent to
  `duplicated(false, false)` — every occurrence in a duplicate group flagged.
- [`DataFrame::ndistinct`](ndistinct.md): counts unique combinations instead of
  flagging individual rows.
- [`DataFrame::features`](features.md): narrow the frame to the feature(s) that
  define a "duplicate" before calling `duplicated()`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtypes.html">
    <span class="label">Previous</span>
    <span class="title">dtypes</span>
  </a>
  <a class="next-link" href="encode.html">
    <span class="label">Next</span>
    <span class="title">encode</span>
  </a>
</div>

