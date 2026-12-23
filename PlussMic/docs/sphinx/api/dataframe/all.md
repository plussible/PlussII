<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a871f3b02572 -->

# DataFrame::all

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::all(bool skipnull = true) const
Shelf DataFrame::all(Axis axis, bool skipnull = true) const
```

## What It Does

Reports whether **every** value is `true` along the requested axis, over every `Bool`
`Series` feature currently on the frame — the counterpart to [`any()`](any.md), which
only requires one. Every feature it reduces over must already be a `Bool` `Series`.
`all()` itself carries no feature selector: it always reduces over the *entire*
current frame, so a frame that mixes boolean flags with other feature types must be
narrowed down first with [`features()`](features.md) — `checks.features({"in_stock",
"paid"}).all()`, not a `features` argument on `all()` itself.

The two overloads differ only in whether you supply an axis: the short overload always
reduces `Axis::Case` (down each feature's cases); the longer overload lets you choose
`Axis::Feature` instead (across each row's selected features).

- `all()`'s result is labeled by feature name (`Axis::Case`) or by case index
  (`Axis::Feature`), and prints like a small labeled `Series`, not like a row sliced
  from the source frame.
- Every feature on the current frame must already be a `Bool` `Series` — narrow with
  [`features()`](features.md) first whenever the frame contains non-boolean columns.
- A missing value never makes an `all()` result `false` by itself; it can only make
  the result `NULL` (under `skipnull = false`) or be silently excluded (under
  `skipnull = true`).
- An empty selection (a frame with zero cases, or narrowed to zero features) is a
  validation error, not a vacuously-`true` result.

## Parameters

**axis** (`Axis`, default `Axis::Case` when omitted)

Reduction direction. `Axis::Case` reduces down each feature's cases, producing one
`true`/`false` per feature — "was this flag true on every single row?" `Axis::Feature`
reduces across each row's selected features instead, producing one `true`/`false` per
case — "does this row satisfy every selected flag?", a common eligibility-gate shape.

**skipnull** (`bool`, default `true`)

Controls how a missing value affects the reduction's validity. A missing cell is
always treated as `true` while computing the `true`/`false` value itself — a null can
never *cause* an `all()` result to be `false` on its own, since it's excluded rather
than counted as a failing observation. What `skipnull` changes is whether that
computed result is trusted:

- `true` (the default): the result is reported as-is, regardless of any nulls present.
- `false`: if any cell that participated in a reduction was missing, that reduction's
  result comes back `NULL` instead of the computed `true`/`false`.

## Returns

`Shelf`
    One `Bool` entry per participating feature (`Axis::Case`, the default) or per case
    (`Axis::Feature`), holding whether every value was `true`.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check whether each flag was true on every case, the default axis.

<!-- example: table/reference/dataframe/all_1.cpp -->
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

  auto always_true = checks.features({"in_stock", "paid"}).all();
  std::cout << always_true; std::cout << "\n";
  return 0;
}
```

Output

```text
in_stock  false
    paid  false
ptype: Series
```
<!-- /example -->

### Example 2

Use `Axis::Feature` to ask, per row, whether *both* flags are set — a "ready to ship" eligibility gate.

<!-- example: table/reference/dataframe/all_2.cpp -->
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
  auto ready_to_ship = checks.features({"in_stock", "paid"}).all(Axis::Feature);
  std::cout << ready_to_ship; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  false
2  false
3  true
4  false
5  true
ptype: Series
```
<!-- /example -->

### Example 3

See how `skipnull` affects a reduction that includes a missing value.

<!-- example: table/reference/dataframe/all_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto priority_valid = pluss::make_series({true, true, false, true}, pluss::ScalarType::Bool);
  auto flags = DataFrame({
      {"is_priority", Shelf(pluss::make_series({true, false, false, false}, pluss::ScalarType::Bool), priority_valid)},
  });

  auto lenient = flags.all();
  std::cout << lenient; std::cout << "\n";

  auto strict = flags.all(false);
  std::cout << strict; std::cout << "\n";
  return 0;
}
```

Output

```text
is_priority  false
ptype: Series

is_priority  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: an argument outside its allowed range.

<!-- example: table/reference/dataframe/all_4.cpp -->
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
    auto r = df.all();
    std::cout << "all: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::all: feature 'id' must be a Bool Series
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/all_5.cpp -->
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
    auto lenient = bad.all();
  } catch (const pluss::Error& e) {
    std::cout << "all: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
all: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::any`](any.md): require only one participating value to be `true`
  instead of every one, sharing the same parameter shape.
- [`DataFrame::count`](count.md): counts non-missing cells instead of testing
  truthiness.
- [`DataFrame::features`](features.md): narrow the frame to the boolean feature(s)
  `all()` should reduce over.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align.html">
    <span class="label">Previous</span>
    <span class="title">align</span>
  </a>
  <a class="next-link" href="any.html">
    <span class="label">Next</span>
    <span class="title">any</span>
  </a>
</div>

