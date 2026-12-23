<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b6e812347843 -->

# DataFrame::transform

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
// Whole-frame, shelf-wise
DataFrame DataFrame::transform(const std::function<Shelf(const Shelf&)>& fn) const
DataFrame DataFrame::transform(const std::function<Shelf(const Shelf&)>& fn, Axis axis) const  // axis must be Axis::Feature

// One or several features via structured specs
DataFrame DataFrame::transform(pluss::RangeView<TransformSpec> specs) const

// Row-wise (Axis::Case only)
Shelf DataFrame::transform(const std::function<ShelfValue(const DataFrame&)>& fn, Axis axis) const
DataFrame DataFrame::transform(const std::function<DataFrame(const DataFrame&)>& fn, Axis axis, ResultShape shape = ResultShape::Infer) const
```

## What It Does

Rewrites feature values by applying a user-supplied function, in several shapes
depending on which overload you reach for:

- **Whole-frame, shelf-wise** (`transform(fn)`): applies `fn` to *every* feature's
  `Shelf` independently, replacing each with `fn`'s result. The `Axis` overload is
  the same thing spelled out explicitly — it requires `Axis::Feature` and throws
  otherwise, pointing you at the row-wise `DataFrame`-callback overload for
  `Axis::Case` instead.
- **One or several features via `TransformSpec`** (`transform(specs)`): apply a
  different `Shelf`-callback to each of one or several named features in one call —
  `transform({{"sales", fn}})` targets just `"sales"`; every feature not named in
  `specs` is left untouched.
- **Row-wise** (`Axis::Case` only): the two least common overloads. The
  `ShelfValue`-callback form calls `fn` once per case (each case observed as a
  one-row `DataFrame`) and expects a single scalar back, concatenating the results
  into one `Shelf` — every returned value must share the same `ShelfKind`. The
  `DataFrame`-callback form is the same per-case iteration but expects a `DataFrame`
  back each time, controlled by `shape`: `ResultShape::Infer` (the default) imposes
  no consistency check at all; `Reduce`/`Preserve` require exactly one output row per
  case; `Expand` requires every case's callback result to share the same case count
  and feature schema.

To *derive a brand-new feature* from the whole frame (rather than rewrite an existing
one from its own values), reach for [`assign()`](assign.md) instead — `transform()`'s
`TransformSpec` overload only ever sees one feature's own `Shelf` at a time, so it
can rewrite an existing feature but never create one that doesn't already exist.

- `transform(fn)` (no `specs`) always applies `fn` to every feature; use the
  `TransformSpec` overload to target specific, already-existing features instead.
- `transform()` can only **rewrite** features that already exist on the frame —
  passing a name not already present throws. To **create** a new feature, use
  [`assign()`](assign.md) instead.
- Every returned `Shelf` (whole-frame and `TransformSpec` overloads) must have the
  same length as the frame's case count, or the call throws.
- For the row-wise `DataFrame`-callback overload, `ResultShape::Infer` (the
  default) performs **no** shape consistency check across cases at all — reach for
  `Reduce`, `Preserve`, or `Expand` explicitly when you need that guarantee enforced.

## Parameters

**fn**

The transform function. Its signature (`Shelf(const Shelf&)`, `ShelfValue(const
DataFrame&)`, or `DataFrame(const DataFrame&)`) selects which overload is called. A
returned `Shelf` must match the frame's case count.

**axis** (`Axis`)

For the whole-frame overload, must be `Axis::Feature` (throws otherwise). For the
row-wise overloads, must be `Axis::Case` (throws otherwise) — `axis` exists on these
signatures mainly to make the row-wise-vs-feature-wise choice explicit at the call
site.

**specs** (`pluss::RangeView<TransformSpec>`)

A list of `{feature, expr}` pairs, each naming one existing feature and the
`Shelf`-callback to apply to it. A single-element list targets just one feature.

**shape** (`ResultShape`, default `Infer`, row-wise `DataFrame`-callback overload
only)

Controls what consistency is required across every case's callback result:
`Infer` (no check), `Reduce`/`Preserve` (each result must be exactly one row;
`Preserve` additionally requires the same feature schema as the input),
`Expand` (every result must share the same case count and feature schema as each
other).

## Returns

`DataFrame`
    (Most overloads) A new frame with the targeted feature(s) rewritten.

`Shelf`
    (Row-wise `ShelfValue`-callback overload) One entry per case, concatenated from
    each case's scalar result.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Rewrite every feature with the same shelf-level function.

<!-- example: table/reference/dataframe/transform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto clipped = orders.transform([](const Shelf& t) {
    return t.kind() == ShelfKind::Series ? t.clip(0.0, 110.0) : t;
  });
  std::cout << clipped; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     110    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Rewrite just one named feature with a `TransformSpec`, leaving the rest of the frame alone by construction rather than by the callback's own logic.

<!-- example: table/reference/dataframe/transform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto sales_clipped = orders.transform({
      {"sales", [](const Shelf& t) { return t.clip(0.0, 110.0); }},
  });
  std::cout << sales_clipped; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     110    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

Rewrite two named features with different callbacks in one call.

<!-- example: table/reference/dataframe/transform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto both = orders.transform({
      {"id",    [](const Shelf& t) { return t.add(100.0); }},
      {"sales", [](const Shelf& t) { return t.clip(0.0, 110.0); }},
  });
  std::cout << both; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 101   100    Accra 
1    | 102   110    Tema  
2    | 103   90     Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/transform_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto sales_clipped = bad.transform({
        {"sales", [](const Shelf& t) { return t.clip(0.0, 110.0); }},
    });
  } catch (const pluss::Error& e) {
    std::cout << "transform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transform: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::assign`](assign.md): derive one or more **new** features from
  whole-frame expressions, including creating a feature that doesn't already exist —
  the tool to reach for when `transform()`'s existing-feature-only `TransformSpec`
  overload isn't enough.
- [`DataFrame::map`](map.md): a scalar-per-cell transform (`ShelfValue -> ShelfValue`,
  skipping nulls automatically), a narrower tool than this method's `Shelf`-wide
  callbacks.
- [`DataFrame::fold`](fold.md), [`DataFrame::flow`](flow.md): other whole-frame
  callback-driven reductions and transformations.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="top.html">
    <span class="label">Previous</span>
    <span class="title">top</span>
  </a>
  <a class="next-link" href="transpose.html">
    <span class="label">Next</span>
    <span class="title">transpose</span>
  </a>
</div>

