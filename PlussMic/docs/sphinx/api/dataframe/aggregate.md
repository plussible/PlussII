<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d03113246cdc -->

# DataFrame::aggregate

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameView DataFrame::aggregate(pluss::RangeView<SummarySpec> specs, bool render = false) const
```

## What It Does

Collapses the whole frame down to a single summary row: each `SummarySpec` in `specs`
names a source feature, a reduction (`SummaryOp`), and an output column name, and
`aggregate()` computes one scalar per spec, packing all of them side by side into a
one-row `DataFrameView` labeled `"summary"`. It is the "dashboard row" counterpart to
[`describe()`](describe.md) — where `describe()` gives you a fixed, canned set of
statistics per feature, `aggregate()` lets you hand-pick exactly which statistics on
exactly which features go into a single, custom summary row, in whatever order you
like.

Internally, `aggregate()` is a thin `DataFrameView` wrapper around the frame-oriented
`summarize()`; use `summarize()` directly if you want the plain one-row `DataFrame`
without the view's auto-render behavior.

- Duplicate output names (whether explicit or auto-generated) are rejected up front,
  before any reduction runs — give each spec a distinct output name.
- `Count`/`Ndistinct` tolerate any feature kind; every other `SummaryOp` requires a
  numeric `Series` feature and throws otherwise.
- `Sum` on an all-null numeric feature (after dropping nulls) returns `0`, and `Prod`
  returns `1` — the identity element for each operation — rather than `NaN`; every
  other op returns `NaN` in that case.
- `aggregate()` always collapses to exactly one row; for a per-group breakdown instead
  of a single summary row, use [`group`](group.md).

## Parameters

**specs** (`pluss::RangeView<SummarySpec>`)

An ordered list of `SummarySpec{output, feature, op}` instructions, one per output
column:

- **`feature`** (`std::string`): the source column to reduce. Cannot be empty.
- **`op`** (`SummaryOp`, default `Mean`): the reduction to apply —
  `Count`, `Ndistinct`, `Sum`, `Mean`, `Median`, `Min`, `Max`, `Std`, `Var`, or `Prod`.
  `Count` and `Ndistinct` accept a feature of any kind (they count non-null values or
  distinct non-null values respectively); every other op requires `feature` to be a
  numeric `Series` and throws `"DataFrame::summarize: numeric reductions require
  numeric Series feature"` otherwise.
- **`output`** (`std::string`): the name of the resulting column. Leave it empty to
  auto-generate one as `"{feature}_{op_name}"` (for example, `amount_max` for
  `{"", "amount", SummaryOp::Max}`) — note the auto-generated name for `Ndistinct` is
  `"{feature}_ndistinct"`, not `"{feature}_nunique"`.

Two specs that resolve to the same output name (whether both explicit or one
auto-generated) are rejected with `"DataFrame::summarize: duplicate output name
'<name>'"` — give every spec a distinct `output`, or vary the auto-generated name by
using different `feature`/`op` combinations.

**render** (`bool`, default `false`)

Display toggle for the returned `DataFrameView`, following the same convention as
[`head()`](head.md): `false` returns a quiet view you print explicitly; `true` allows
the view to auto-render itself in a temporary-expression context.

## Returns

`DataFrameView`
    A one-row view (case label `"summary"`) with one output column per spec, in the
    order the specs were given.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Build a compact summary row from three different reductions.

<!-- example: table/reference/dataframe/aggregate_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });

  auto summary = orders.aggregate({
      {"total_amount", "amount", DataFrame::SummaryOp::Sum},
      {"avg_amount", "amount", DataFrame::SummaryOp::Mean},
      {"n_orders", "region", DataFrame::SummaryOp::Count},
  });
  std::cout << summary; std::cout << "\n";
  return 0;
}
```

Output

```text
============================================
        | total_amount  avg_amount  n_orders
--------------------------------------------
summary | 560           112         5       
--------------------------------------------
[1 cs x 3 feat]
```
<!-- /example -->

### Example 2

Leave `output` empty and let PlussMic auto-name the result column.

<!-- example: table/reference/dataframe/aggregate_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  auto summary = orders.aggregate({
      {"", "amount", DataFrame::SummaryOp::Max},
  });
  std::cout << summary; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
        | amount_max
--------------------
summary | 200       
--------------------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 3

Pass `render = true` and let the returned view print itself, with no explicit `std::cout` at all.

<!-- example: table/reference/dataframe/aggregate_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  orders.aggregate({
      {"total_amount", "amount", DataFrame::SummaryOp::Sum},
  }, true);
  std::cout << orders << "\n";
  return 0;
}
```

Output

```text
======================
        | total_amount
----------------------
summary | 560         
----------------------
[1 cs x 1 feat]
=====================
     | region  amount
---------------------
0    | East    120   
1    | West    85    
2    | East    200   
3    | West    60    
4    | East    95    
---------------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 4

A non-numeric feature under a numeric-only `SummaryOp`, and two specs that collide on the same output name, each throw.

<!-- example: table/reference/dataframe/aggregate_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  try {
    auto bad = orders.aggregate({
        {"bad", "region", DataFrame::SummaryOp::Sum},
    });
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    auto dup = orders.aggregate({
        {"x", "amount", DataFrame::SummaryOp::Sum},
        {"x", "amount", DataFrame::SummaryOp::Mean},
    });
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::summarize: numeric reductions require Series feature
DataFrame::summarize: duplicate output name 'x'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/aggregate_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"region", Shelf(pluss::make_note({"East", "West", "East", "West", "East"}))},
      {"amount", Shelf(pluss::make_series({120.0, 85.0, 200.0, 60.0, 95.0}))},
  });
  DataFrame bad;
  try {
    bad.aggregate({
        {"total_amount", "amount", DataFrame::SummaryOp::Sum},
    }, true);
  } catch (const pluss::Error& e) {
    std::cout << "aggregate: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
aggregate: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::describe`](describe.md): a fixed, canned set of per-feature statistics,
  computed without hand-writing `SummarySpec`s.
- [`DataFrame::group`](group.md): the grouped analogue — one summary row per key
  instead of one row for the whole frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="add.html">
    <span class="label">Previous</span>
    <span class="title">add</span>
  </a>
  <a class="next-link" href="align.html">
    <span class="label">Next</span>
    <span class="title">align</span>
  </a>
</div>

