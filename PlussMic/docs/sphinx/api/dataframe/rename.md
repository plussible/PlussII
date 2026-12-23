<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 04a81f09aaf3 -->

# DataFrame::rename

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rename(std::string_view old_name, std::string new_name) const
DataFrame DataFrame::rename(pluss::RangeView<std::pair<std::string_view, std::string_view>> renames) const
DataFrame DataFrame::rename(std::initializer_list<std::pair<std::string_view, std::string_view>> renames) const
DataFrame DataFrame::rename(pluss::RangeView<std::string_view> feature_names) const

template <class NameRange>
DataFrame DataFrame::rename(const NameRange& feature_names) const

DataFrame DataFrame::rename(std::initializer_list<const char*> feature_names) const
```

## What It Does

Changes feature names without touching a single value, dtype, or case label. Two
distinct shapes are supported, and picking the right one matters:

- **Targeted rename** (`old_name`/`new_name`, or a collection of `(old_name, new_name)`
  pairs): rename one or a few specific features by name, leaving every other feature's
  name untouched. This is the overload to reach for almost all the time.
- **Full-axis replace** (a plain list of names, with no pairing): replace *every* feature
  name at once, positionally, left to right. The list you pass must have exactly
  `nfeatures()` entries, in the exact order the current features already appear — this
  overload does not know or care what the old names were, it only knows position.

Mixing these up is the most common mistake: passing a short list intending a targeted
rename will instead try to rename *every* feature positionally (and fail or misname
things if the count doesn't match). Use the pair-based overloads unless you genuinely
mean "replace the entire schema in one shot."

- The full-axis overload (a plain list, no pairing) requires the list length to match
  `nfeatures()` exactly. A shorter or longer list is a programming error, not something
  `rename()` pads or truncates for you.
- `rename()` never changes values, dtypes, feature order, or case labels — it is a
  pure schema-naming operation.
- For an in-place variant on a single feature, see [`rename_()`](rename_.md) (note the
  trailing underscore, the project-wide convention for mutating siblings of a
  non-mutating method).

## Parameters

**old_name** (`std::string_view`)

Existing feature name to rename, for the single-rename overload.

**new_name** (`std::string`)

Replacement name for `old_name`.

**renames** (`pluss::RangeView<std::pair<std::string_view, std::string_view>>` /
`std::initializer_list<std::pair<std::string_view, std::string_view>>`)

A collection of `(old_name, new_name)` pairs, applied together. Features not named in
`renames` keep their current name.

**feature_names** (`pluss::RangeView<std::string_view>` /
`std::initializer_list<const char*>`)

A full replacement name list, applied **positionally** to every feature on the frame,
left to right. Must have exactly `nfeatures()` entries. Any container of
`std::string_view`-convertible names (`std::vector<std::string>`, `std::set<std::string>`,
and similar) works too, via a generic template overload — not just a braced list or an
explicit `RangeView`.

## Returns

`DataFrame`
    A new frame with the requested names applied. Feature order, values, dtypes, and the
    case axis are all unchanged — only names move.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Rename two specific features, leaving the rest alone.

<!-- example: table/reference/dataframe/rename_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });

  auto out = df.rename({{"sales", "revenue"}, {"city", "location"}});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================================
     | order_id  revenue  location
----------------------------------
0    | 101       100      Accra   
1    | 102       120      Tema    
2    | 103       90       Kumasi  
----------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Rename a single feature with the shorthand two-argument overload.

<!-- example: table/reference/dataframe/rename_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto out = df.rename("sales", "revenue");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
================================
     | order_id  revenue  city  
--------------------------------
0    | 101       100      Accra 
1    | 102       120      Tema  
2    | 103       90       Kumasi
--------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

Replace every feature name at once, positionally.

<!-- example: table/reference/dataframe/rename_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto out = df.rename({"id_new", "revenue", "location"});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
================================
     | id_new  revenue  location
--------------------------------
0    | 101     100      Accra   
1    | 102     120      Tema    
2    | 103     90       Kumasi  
--------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/rename_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.rename("nope", "x");
    std::cout << "rename: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::rename: unknown column 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rename_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103}))},
      {"sales",    Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",     Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto out = bad.rename("sales", "revenue");
  } catch (const pluss::Error& e) {
    std::cout << "rename: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rename: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::rename_`](rename_.md): the in-place, mutating single-feature rename.
- [`DataFrame::drop`](drop.md): remove features instead of renaming them.
- [`DataFrame::features`](features.md): read the current feature names before deciding
  how to rename them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rdiv.html">
    <span class="label">Previous</span>
    <span class="title">rdiv</span>
  </a>
  <a class="next-link" href="rename_.html">
    <span class="label">Next</span>
    <span class="title">rename_</span>
  </a>
</div>

