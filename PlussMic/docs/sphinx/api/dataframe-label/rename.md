<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a00d60879f5b -->

# DataFrameLabelAccessor::rename

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
DataFrame DataFrameLabelAccessor::rename(pluss::RangeView<DataFrame::LabelRename> renames) const
DataFrame DataFrameLabelAccessor::rename(std::initializer_list<DataFrame::LabelRename> renames) const
```

## What It Does

Renames one or more case-label levels by explicit `{from, to}` pairs. Unlike
[`names()`](names.md)'s renaming overloads, you don't have to rename every
level — just the ones you list. Requires a structured (multi-level) frame;
values, row order, and the displayed composite label text are all unaffected —
only the level *names* returned by [`names()`](names.md) (and usable with
[`part(name)`](part.md)) change.

- Every `from` must name an existing level; every `to` must be unique across
  the whole rename set (you can't collapse two levels into the same name).
- Throws if the frame isn't structured — there are no levels to rename.

## Parameters

**renames** (`pluss::RangeView<DataFrame::LabelRename>` /
`std::initializer_list<DataFrame::LabelRename>`)

One or more `{from, to}` pairs — each `from` must name an existing level, and
no two renames may target the same `to`.

## Returns

`DataFrame`
    A new frame with the named levels renamed; values and row order unchanged.

## Practical Examples

### Example 1

Rename one level of a 2-level structured frame, leaving the other untouched.

<!-- example: table/reference/dataframe_label/rename_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  std::cout << grouped; std::cout << "\n";

  for (const auto& name : grouped.labels().names()) {
    std::cout << name << " ";
  }
  auto renamed = grouped.labels().rename({{"region", "area"}});
  std::cout << renamed; std::cout << "\n";

  for (const auto& name : renamed.labels().names()) {
    std::cout << name << " ";
  }
  return 0;
}
```

Output

```text
===================
            | sales
-------------------
east/Boston | 10   
east/NYC    | 20   
west/LA     | 30   
west/SF     | 40   
-------------------
[4 cs x 1 feat]
region city ===================
            | sales
-------------------
east/Boston | 10   
east/NYC    | 20   
west/LA     | 30   
west/SF     | 40   
-------------------
[4 cs x 1 feat]
area city 
```
<!-- /example -->

### Example 2

Rename both levels at once, with two `{from, to}` pairs in a single call.

<!-- example: table/reference/dataframe_label/rename_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  auto renamed_both = grouped.labels().rename({{"region", "area"}, {"city", "town"}});

  for (const auto& name : renamed_both.labels().names()) {
    std::cout << name << " ";
  }
  return 0;
}
```

Output

```text
area town 
```
<!-- /example -->

### Example 3

Call `rename()` on an unstructured frame, to see it throw.

<!-- example: table/reference/dataframe_label/rename_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"sales", Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});

  try {
    auto out = orders.labels().rename({{"region", "area"}});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::rename_caselbls: current DataFrame has no case levels
```
<!-- /example -->

### Example 4

Rename two different levels to the same target name, to see a different throw.

<!-- example: table/reference/dataframe_label/rename_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  try {
    auto out = grouped.labels().rename({{"region", "area"}, {"city", "area"}});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::rename_caselbls: duplicate target case label 'area'
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::names`](names.md): list current level names, or
  rename **all** of them positionally in one call.
- [`DataFrameLabelAccessor::order`](order.md),
  [`DataFrameLabelAccessor::swap`](swap.md): reorder levels rather than rename
  them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pos.html">
    <span class="label">Previous</span>
    <span class="title">pos</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>

