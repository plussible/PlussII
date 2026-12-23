<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bf64274d1614 -->

# DataFrameLabelAccessor::names

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
std::vector<std::string> DataFrameLabelAccessor::names() const
DataFrame DataFrameLabelAccessor::names(pluss::RangeView<std::string_view> names) const
DataFrame DataFrameLabelAccessor::names(std::initializer_list<std::string_view> names) const
template <typename NameRange> DataFrame DataFrameLabelAccessor::names(const NameRange& names_) const
```

## What It Does

The no-argument overload lists the current case-label level names, in level
order — empty if the frame isn't structured. The `names`-taking overloads
**rename** every level in one call: you must supply exactly one new name per
existing level, positionally, and the result is exactly
[`rename()`](rename.md) applied with `{old_name, new_name}` pairs built from
that positional pairing.

- The renaming overloads require **exactly** one name per existing level — you
  can't rename a subset; use [`rename()`](rename.md) for that.
- On an unstructured frame, `names()` (no arguments) returns an empty vector,
  and the renaming overloads have nothing to operate on.

## Parameters

**names** (renaming overloads)

One replacement name per existing level, in level order. Must match the
current level count exactly.

## Returns

`std::vector<std::string>`
    (No-argument overload) The current level names, in order; empty if
    unstructured.

`DataFrame`
    (`names`-taking overloads) A new frame with every level renamed.

## Practical Examples

### Example 1

List level names, then rename all of them at once.

<!-- example: table/reference/dataframe_label/names_1.cpp -->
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
  auto renamed = grouped.labels().names({"area", "town"});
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
area town 
```
<!-- /example -->

### Example 2

Pass fewer names than existing levels, to see the renaming overload throw.

<!-- example: table/reference/dataframe_label/names_2.cpp -->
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
    auto out = grouped.labels().names({"area"});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::labels().names: expected one name per current label level
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/dataframe_label/names_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"west", "west", "east", "east"}))},
       {"city",   Shelf(pluss::make_note({"SF", "LA", "NYC", "Boston"}))},
       {"sales",  Shelf(pluss::make_series({40.0, 30.0, 20.0, 10.0}))}});
  auto grouped = readings.labels().set({"region", "city"}, true, "/");
  std::cout << grouped; std::cout << "\n";

  for (const auto& name : grouped.labels().names()) {
    std::cout << name << " ";
  }
  auto renamed = grouped.labels().names({"area", "town"});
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
west/SF     | 40   
west/LA     | 30   
east/NYC    | 20   
east/Boston | 10   
-------------------
[4 cs x 1 feat]
region city ===================
            | sales
-------------------
west/SF     | 40   
west/LA     | 30   
east/NYC    | 20   
east/Boston | 10   
-------------------
[4 cs x 1 feat]
area town 
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::rename`](rename.md): rename a subset of levels by
  explicit `{from, to}` pairs.
- [`DataFrameLabelAccessor::part`](part.md): read a single level by its current
  name.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="monotonic.html">
    <span class="label">Previous</span>
    <span class="title">monotonic</span>
  </a>
  <a class="next-link" href="notnull.html">
    <span class="label">Next</span>
    <span class="title">notnull</span>
  </a>
</div>

