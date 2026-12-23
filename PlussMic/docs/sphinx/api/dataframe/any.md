<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b266dd58a16b -->

# DataFrame::any

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::any(bool skipnull = true) const
Shelf DataFrame::any(Axis axis, bool skipnull = true) const
```

## What It Does

Reports whether **at least one** value is `true` along the requested axis, over
every `Bool` `Series` feature currently on the frame. Every feature it reduces over
must already be a `Bool` `Series` — `any()` never coerces numbers, `Note`,
`Timeline`, or `TimeIndex` columns into truthiness the way some languages implicitly
do. `any()` itself carries no feature selector: it always reduces over the *entire*
current frame, so a frame that mixes boolean flags with other feature types must be
narrowed down first with [`features()`](features.md) — `checks.features({"in_stock",
"paid"}).any()`, not a `features` argument on `any()` itself.

The two overloads differ only in whether you supply an axis: the short overload always
reduces `Axis::Case` (down each feature's cases); the longer overload lets you choose
`Axis::Feature` instead (across each row's selected features).

- `any()`'s result is labeled by feature name (`Axis::Case`) or by case index
  (`Axis::Feature`), and prints like a small labeled `Series`, not like a row sliced
  from the source frame.
- Every feature on the current frame must already be a `Bool` `Series` — narrow with
  [`features()`](features.md) first whenever the frame contains non-boolean columns.
- A missing value never makes an `any()` result `true` by itself; it can only make the
  result `NULL` (under `skipnull = false`) or be silently ignored (under
  `skipnull = true`).

## Parameters

**axis** (`Axis`, default `Axis::Case` when omitted)

Reduction direction. `Axis::Case` reduces down each feature's cases, producing one
`true`/`false` per feature — "did this flag ever fire across all rows?" `Axis::Feature`
reduces across each row's selected features instead, producing one `true`/`false` per
case — "did this row have at least one flag set?"

**skipnull** (`bool`, default `true`)

Controls how a missing value affects the reduction's validity. A missing cell is
always treated as `false` while computing the `true`/`false` value itself — a null can
never *cause* an `any()` result to be `true` on its own. What `skipnull` changes is
whether that computed result is trusted:

- `true` (the default): the result is reported as-is, regardless of any nulls present.
- `false`: if any cell that participated in a reduction was missing, that reduction's
  result comes back `NULL` instead of the computed `true`/`false` — even though the
  value was still computed the same way underneath.

## Returns

`Shelf`
    One `Bool` entry per participating feature (`Axis::Case`, the default) or per case
    (`Axis::Feature`), holding whether at least one value was `true`.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check whether each flag ever fires across all cases, the default axis.

<!-- example: table/reference/dataframe/any_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto checks = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"in_stock", Shelf(pluss::make_series({true, true, false, true, false, true}, pluss::ScalarType::Bool))},
      {"paid",     Shelf(pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool))},
  });

  auto ever_true = checks.features({"in_stock", "paid"}).any();
  std::cout << ever_true; std::cout << "\n";
  return 0;
}
```

Output

```text
in_stock  true
    paid  true
ptype: Series
```
<!-- /example -->

### Example 2

Use `Axis::Feature` to ask, per row, whether *either* flag is set — a common "does this case need any attention?" check.

<!-- example: table/reference/dataframe/any_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto checks = DataFrame({
      {"order_id", Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"in_stock", Shelf(pluss::make_series({true, true, false, true, false, true}, pluss::ScalarType::Bool))},
      {"paid",     Shelf(pluss::make_series({true, false, false, true, false, true}, pluss::ScalarType::Bool))},
  });
  auto needs_attention = checks.features({"in_stock", "paid"}).any(Axis::Feature);
  std::cout << needs_attention; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  true
4  false
5  true
ptype: Series
```
<!-- /example -->

### Example 3

See how `skipnull` affects a reduction that includes a missing value.

<!-- example: table/reference/dataframe/any_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto priority_valid = pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool);
  auto flags = DataFrame({
      {"is_priority", Shelf(pluss::make_series({true, false, false, false}, pluss::ScalarType::Bool), priority_valid)},
  });

  auto lenient = flags.any();
  std::cout << lenient; std::cout << "\n";

  auto strict = flags.any(false);
  std::cout << strict; std::cout << "\n";
  return 0;
}
```

Output

```text
is_priority  true
ptype: Series

is_priority  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: an argument outside its allowed range.

<!-- example: table/reference/dataframe/any_4.cpp -->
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
    auto r = df.any();
    std::cout << "any: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::any: feature 'id' must be a Bool Series
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/any_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto priority_valid = pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool);
  auto flags = DataFrame({
      {"is_priority", Shelf(pluss::make_series({true, false, false, false}, pluss::ScalarType::Bool), priority_valid)},
  });
  DataFrame bad;
  try {
    auto lenient = bad.any();
  } catch (const pluss::Error& e) {
    std::cout << "any: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
any: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::all`](all.md): require every participating value to be `true` instead
  of at least one, sharing the same parameter shape.
- [`DataFrame::count`](count.md): counts non-missing cells instead of testing
  truthiness.
- [`DataFrame::features`](features.md): narrow the frame to the boolean feature(s)
  `any()` should reduce over.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="all.html">
    <span class="label">Previous</span>
    <span class="title">all</span>
  </a>
  <a class="next-link" href="arrange.html">
    <span class="label">Next</span>
    <span class="title">arrange</span>
  </a>
</div>

