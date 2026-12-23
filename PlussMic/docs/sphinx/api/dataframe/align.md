<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8a27c3e7394b -->

# DataFrame::align

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::align(const AlignSpec& spec) const
DataFrame DataFrame::align(const Shelf& new_label) const
```

## What It Does

Reindexes the frame onto a new target case-label axis, a new target feature order, or
both at once — the general-purpose "make this frame line up with a shape I already
know" tool. Every source case is matched to a target case *by label value*, not by
physical row position: a case label that appears in the target axis is looked up
among the source's rows carrying that same label (matched in order, for the rare case
of repeated labels), and a target label that has no match in the source becomes a
brand-new row, filled with the null cell (or with `fill`, if provided).

`align(new_label)` is the shorthand that only touches the case axis, leaving every
feature untouched. `align(spec)` is the full form: an `AlignSpec` can reorder features
independently of case labels, introduce brand-new feature columns that don't exist in
the source at all (also null- or fill-filled), or restrict the output to a smaller
feature subset — all in the same call.

- Matching is by case-label *value*, not physical position — this is what
  distinguishes `align()` from a plain [`take()`](take.md)-style reorder.
- A missing target feature is manufactured wholesale rather than rejected, unlike
  [`features()`](features.md)'s multi-name projection, which throws on an unknown
  name.
- `fill` only rescues `Series`-kind gaps from `NULL`; text and calendar features stay
  `NULL` regardless.
- [`DataFrame::conform`](conform.md) builds on `align()`: it matches feature order to
  another frame's exact feature list first, then calls the case-only overload of
  `align()` to match that frame's case order too.

## Parameters

**new_label** (`const Shelf&`, case-only overload)

The target case-label axis, in the exact order you want the output rows in. Equivalent
to `align(AlignSpec{.label = new_label})`.

**spec** (`const AlignSpec&`)

- **`label`** (`std::optional<Shelf>`, default unset): target case-label axis. Leave
  unset to keep the frame's existing case axis unchanged while still reordering
  features via `features`.
- **`features`** (`std::vector<std::string>`, default empty): target feature order.
  Leave empty to keep every existing feature, in its existing order. A name in this
  list that doesn't exist on the source frame becomes a brand-new, entirely missing
  column in the output (filled with `fill`, if set) rather than an error — `align()`
  never rejects an unknown target feature name the way [`features()`](features.md)
  does.
- **`fill`** (`std::optional<double>`, default unset): a numeric value used to fill
  any newly introduced gap — a target case label absent from the source, or a target
  feature absent entirely — instead of leaving it as `NULL`. `fill` only ever applies
  to `Series`-kind (numeric) columns; a `Note`/`Timeline`/`TimeIndex` gap is always
  `NULL` regardless of `fill`, since there is no sensible way to "fill" a missing
  string or date with a `double`.

## Returns

`DataFrame`
    A new frame reindexed onto the requested case axis and/or feature order. Existing
    cells are carried over unchanged; new gaps are `NULL` unless `fill` says otherwise.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Reindex onto a new case-label order that includes one label absent from the source.

<!-- example: table/reference/dataframe/align_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));

  auto target = Shelf(pluss::make_note({"p2", "p4", "p1"}));
  auto reindexed = prices.align(target);
  std::cout << reindexed; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | price  grade
-------------------
p2   | 20     B    
p4   | NULL   NULL 
p1   | 10     A    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Restrict and reorder the feature set, introduce a feature that doesn't exist at all, and fill every resulting gap with `0.0`.

<!-- example: table/reference/dataframe/align_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  auto target = Shelf(pluss::make_note({"p2", "p4", "p1"}));
  auto out = prices.align(DataFrame::AlignSpec{
      .label = target,
      .features = {"price", "bonus"},
      .fill = 0.0,
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | price  bonus
-------------------
p2   | 20     0    
p4   | 0      0    
p1   | 10     0    
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

List the same target feature name twice, to see it throw.

<!-- example: table/reference/dataframe/align_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));
  try {
    auto out = prices.align(DataFrame::AlignSpec{.features = {"price", "price"}});
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::align: duplicate target feature 'price'
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/align_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto prices = DataFrame({
      {"price", Shelf(pluss::make_series({10.0, 20.0, 30.0}))},
      {"grade", Shelf(pluss::make_note({"A", "B", "C"}))},
  }, Shelf(pluss::make_note({"p1", "p2", "p3"})));

  auto target = Shelf(pluss::make_note({"p2", "p4", "p1"}));
  DataFrame bad;
  try {
    auto reindexed = bad.align(target);
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::conform`](conform.md): align both feature order and case order to
  match another frame's structure in a single call.
- [`DataFrame::features`](features.md): a stricter feature-subset projection that
  rejects unknown names instead of manufacturing them.
- [`DataFrame::take`](take.md): reorder/select cases by physical position instead of
  by label.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate.html">
    <span class="label">Previous</span>
    <span class="title">aggregate</span>
  </a>
  <a class="next-link" href="all.html">
    <span class="label">Next</span>
    <span class="title">all</span>
  </a>
</div>

