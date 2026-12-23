<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e5f072896b3c -->

# DataFrame::features

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
const std::vector<std::string>& DataFrame::features() const
Shelf DataFrame::features(std::string_view name) const
DataFrame DataFrame::features(std::initializer_list<std::string_view> names) const
DataFrame DataFrame::features(pluss::RangeView<std::string_view> names) const
DataFrame DataFrame::features(StackArray<std::string_view> names) const
```

## What It Does

Three genuinely different behaviors share this one overloaded name, distinguished
entirely by how many names you pass:

- **No arguments** — `features()` returns the frame's ordered list of feature names,
  as a plain `const std::vector<std::string>&`.
- **One name** — `features("sales")` extracts a *single* feature as a `Shelf`, with
  its case labels and display name attached (so printing it shows a
  `Name: sales, ptype: Series`-style footer, exactly like other named `Shelf`
  results).
- **Several names** — `features({"id", "sales"})` (or the equivalent range/
  `StackArray` overloads) projects the frame down to a **subset** `DataFrame`
  containing just those columns, in the order you named them, with every case
  preserved.

Every non-trivial name lookup throws if the name doesn't exist on the frame.

- All three overload families throw if any requested name doesn't exist on the frame.
- The multi-name overload's result order follows the order you list names in, not the
  source frame's order — use this to reorder columns as a side effect of selecting
  them.
- The single-name overload's returned `Shelf` carries the source frame's case labels
  and the feature's own name for display; the no-argument overload returns a plain
  name list with no such attachment.

## Parameters

**name** (`std::string_view`, single-feature overload)

The one feature to extract as a standalone `Shelf`.

**names** (`initializer_list`/`RangeView`/`StackArray` of `std::string_view`,
multi-feature overload)

The features to project, in the order you list them — the result's feature order
follows this list, not the source frame's original order.

## Returns

`const std::vector<std::string>&` (no-argument overload)
    The frame's feature names, in their current order.

`Shelf` (single-name overload)
    The named feature, with case labels and display name attached.

`DataFrame` (multi-name overload)
    A new frame containing only the named features, in the order requested, with
    every case preserved.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

List every feature name.

<!-- example: table/reference/dataframe/features_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));

  std::cout << orders; std::cout << "\n";
  for (const auto& name : orders.features()) {
    std::cout << name << " ";
  }
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
p1   | 1     100    Accra 
p2   | 2     120    Tema  
p3   | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
id sales city 
```
<!-- /example -->

### Example 2

Extract a single feature as a standalone `Shelf`.

<!-- example: table/reference/dataframe/features_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));
  auto sales_col = orders.features("sales");
  std::cout << sales_col; std::cout << "\n";
  return 0;
}
```

Output

```text
p1  100
p2  120
p3  90
Name: sales, ptype: Series
```
<!-- /example -->

### Example 3

Project a named subset into a new frame.

<!-- example: table/reference/dataframe/features_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));
  auto subset = orders.features({"id", "sales"});
  std::cout << subset; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | id    sales
------------------
p1   | 1     100  
p2   | 2     120  
p3   | 3     90   
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/features_4.cpp -->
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
    auto r = df.features("nope");
    std::cout << "features: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame: unknown column 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/features_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    pluss::make_series({1, 2, 3})},
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi"})},
  }, pluss::make_note({"p1", "p2", "p3"}));
  DataFrame bad;
  try {
    auto sales_col = bad.features("sales");
  } catch (const pluss::Error& e) {
    std::cout << "features: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
features: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::nfeatures`](nfeatures.md): the count matching this list's length.
- [`DataFrame::get`](get.md): a null-safe alternative to the single-name overload,
  returning `std::optional<Shelf>` instead of throwing on an unknown name.
- [`DataFrame::drop`](drop.md): the complementary operation — remove named features
  instead of projecting down to them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="feataxis.html">
    <span class="label">Previous</span>
    <span class="title">feataxis</span>
  </a>
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>

