<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1f364eb9df7b -->

# DataFrame::dropnull

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::dropnull(const DropOptions& options) const
DataFrame DataFrame::dropnull(pluss::RangeView<std::string_view> features = {}, bool all = false) const

template <class NameRange>
DataFrame DataFrame::dropnull(const NameRange& features, bool all = false) const
```

## What It Does

Removes rows according to a missing-data rule — the row-removal counterpart to
[`fillnull()`](fillnull.md) (which replaces missing values instead of discarding the
row) and [`isnull()`](isnull.md)/[`notnull()`](notnull.md) (which report missingness
without acting on it). Use `dropnull()` when incomplete rows — a grade that was never
entered, a measurement the sensor missed, a join key that didn't resolve — should be
excluded from whatever computation comes next, rather than papered over with a filled
value.

Two overloads cover the same underlying policy at different levels of explicitness:

- **Short overload** (`features`, `all`): the common case — say which columns to inspect
  for missingness (or leave it empty to inspect every column) and whether *any* or *all*
  of them being missing should trigger a drop.
- **`DropOptions` overload**: the fully explicit route, spelling out `features`, `axis`,
  `all`, and additionally `threshold` (a minimum count of non-missing values a row must
  have to survive) as named value fields — reach for this once the short overload's two
  positional arguments stop being expressive enough.

- `dropnull` removes missing cells only; a `NaN` or an infinity is a value and stays. Use [`dropnan`](dropnan.md), [`dropinf`](dropinf.md) or [`dropinvalid`](dropinvalid.md) for those. See [Missing, NaN and infinity](../../guide/missing_nan_and_inf.md).
- The short overload is the common "drop rows with missing values in these columns"
  route; `DropOptions` is the more explicit route when the null policy — including
  `threshold` — needs to be written out field by field.
- The output preserves the original row order of every surviving case; `dropnull()`
  never reorders rows, it only removes some.
- `student` was never inspected in either example (it wasn't listed in `features`), so a
  missing `student` value would not by itself cause a row to drop — only `quiz` and
  `final` participate in the decision.
- To replace missing values instead of discarding their rows, see
  [`fillnull()`](fillnull.md); to inspect missingness without acting on it at all, see
  [`isnull()`](isnull.md) and [`notnull()`](notnull.md).

## Parameters

**features** (`pluss::RangeView<std::string_view>`, default empty)

Which features to inspect for missingness. Leave this empty to inspect every feature on
the frame. Pass a subset when only certain columns — grading columns, measurement
columns, join keys — should have a say in whether a row survives; missingness in an
unlisted feature is simply not consulted. Any container of `std::string_view`-convertible
names (`std::vector<std::string>`, `std::set<std::string>`, and similar) works too, via a
generic template overload — not just a braced list or an explicit `RangeView`.

**all** (`bool`, default `false`)

The row-drop rule applied across the selected features:

- `false` (the default): drop a row when *any* selected feature is missing — the strict
  reading, "every inspected value must be present."
- `true`: drop a row only when *all* selected features are missing — the lenient
  reading, "keep the row unless it's missing everywhere we're looking."

**options** (`const DropOptions&`)

A structured policy object for the same operation, adding an explicit `axis` (row versus
feature dropping) and `threshold` (minimum count of non-missing values required to keep a
row) alongside `features` and `all`. Reach for this overload when the null policy needs
to be stated field by field in calling code rather than packed into two positional
arguments.

## Returns

`DataFrame`
    A new frame containing only the rows that survive the requested null policy, in
    their original row order.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Drop rows when any selected grading column is missing.

<!-- example: table/reference/dataframe/dropnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 8.0, 0.0}), pluss::make_series(std::vector<bool>{true, false, true, false}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });

  auto out = missing.dropnull({"quiz", "final"}, false);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | student  quiz  final
---------------------------
0    | Ada      10    80   
---------------------------
[1 cs x 3 feat]
```
<!-- /example -->

### Example 2

Spell the same rule through `DropOptions`.

<!-- example: table/reference/dataframe/dropnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 8.0, 0.0}), pluss::make_series(std::vector<bool>{true, false, true, false}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });

  DataFrame::DropOptions options;
  options.features = {"quiz", "final"};
  options.axis = Axis::Case;
  options.all = false;

  auto out = missing.dropnull(options);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | student  quiz  final
---------------------------
0    | Ada      10    80   
---------------------------
[1 cs x 3 feat]
```
<!-- /example -->

### Example 3

`all = true`: only drop a row when *every* selected feature is missing, keeping a row that's missing just one of them.

<!-- example: table/reference/dataframe/dropnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing2 = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 0.0, 5.0}), pluss::make_series(std::vector<bool>{true, false, false, true}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false, false}))},
  });

  auto kept_any = missing2.dropnull({"quiz", "final"}, false);
  std::cout << kept_any; std::cout << "\n";

  auto kept_all = missing2.dropnull({"quiz", "final"}, true);
  std::cout << kept_all; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | student  quiz  final
---------------------------
0    | Ada      10    80   
---------------------------
[1 cs x 3 feat]
===========================
     | student  quiz  final
---------------------------
0    | Ada      10    80   
1    | Bola     NULL  75   
3    | Dede     5     NULL 
---------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/dropnull_4.cpp -->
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
    auto r = df.dropnull({"nope"});
    std::cout << "dropnull: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::dropnull: unknown feature 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/dropnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto missing = DataFrame({
      {"student", pluss::make_note({"Ada", "Bola", "Chen", "Dede"})},
      {"quiz",    Shelf(pluss::make_series({10.0, 0.0, 8.0, 0.0}), pluss::make_series(std::vector<bool>{true, false, true, false}))},
      {"final",   Shelf(pluss::make_series({80.0, 75.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  DataFrame bad;
  try {
    auto out = bad.dropnull({"quiz", "final"}, false);
  } catch (const pluss::Error& e) {
    std::cout << "dropnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropnull: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::fillnull`](fillnull.md): replace missing values instead of dropping rows.
- [`DataFrame::isnull`](isnull.md), [`DataFrame::notnull`](notnull.md): inspect
  missingness first, without removing anything.
- [`DataFrame::drop`](drop.md): remove whole features by name, the schema-level
  counterpart to this row-level operation.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropneginf.html">
    <span class="label">Previous</span>
    <span class="title">dropneginf</span>
  </a>
  <a class="next-link" href="dropposinf.html">
    <span class="label">Next</span>
    <span class="title">dropposinf</span>
  </a>
</div>

