<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c1bb75008010 -->

# DataFrame::encode

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::encode(std::string_view feature, EncodeMode mode = EncodeMode::OneHot, const EncodeOptions& options = {}) const
```

## What It Does

Encodes a single categorical feature into a machine-learning-friendly numeric form, in
one of two modes:

- **`EncodeMode::OneHot`** (the default): replaces `feature` with one `Bool` indicator
  column per distinct value — the standard "dummy variable" / `get_dummies()`-style
  encoding. Each new column is named `"{prefix}{value}"` and holds `true` exactly where
  the source row equals that value, `false` elsewhere, and `NULL` for any row where the
  source itself was missing (every indicator column agrees on which rows are `NULL` —
  a missing category never silently reads as "none of the above").
- **`EncodeMode::Ordinal`**: replaces `feature` in place with a single `Int64` column of
  integer codes, one per distinct value — internally, this mode is a thin wrapper
  around [`factor()`](factor.md), keeping only the `codes` and discarding the level
  list `factor()` would otherwise also give you.

Before `encode()`, the closest existing tools were [`factor()`](factor.md) (which
returns a *separate* `CategoryEncoding{codes, levels}` pair rather than a modified
frame) and [`note().indicate()`](../../dataframe_note_accessor_api_reference) (which does genuine multi-label indicator
expansion for delimiter-separated tag strings, and returns only the new columns rather
than the whole frame). `encode()` is the direct, single-call "turn this one column into
model-ready numbers, in place, on the whole frame" entry point either mode's use case
was previously missing.

- `OneHot` mode only ever compares distinct-value *keys* (the same string-key
  comparison [`factor()`](factor.md) uses via `unify_key_parts`), so it works on
  numeric or calendar features too, not just `Note` text — a small-cardinality
  `Series` of status codes can be one-hot encoded exactly the same way.
- A missing source value propagates as `NULL` to every generated indicator column in
  `OneHot` mode, and to the single code column in `Ordinal` mode — it is never
  silently coerced into `false` or into its own numeric code.
- `sort_levels` controls category order (and therefore both indicator-column order and
  which value gets dropped by `drop_first`, or which value gets code `0`) — pass
  `true` for a stable, data-independent ordering across repeated runs on frames whose
  row order might change.
- `Ordinal` mode is a thin convenience wrapper: `customers.encode(feature,
  EncodeMode::Ordinal, opts)` is equivalent to taking `factor(feature, opts.ordered,
  opts.sort_levels).codes` and splicing it back into the frame at `feature`'s position
  — reach for [`factor()`](factor.md) directly if you also need the level list.

## Parameters

**feature** (`std::string_view`)

The feature to encode. Must exist on the frame; throws
`"DataFrame::encode: unknown feature '<name>'"` otherwise. Works on a feature of any
`Shelf` kind (`Series`, `Note`, `Timeline`, `TimeIndex`) — "distinct value" is
determined the same way [`factor()`](factor.md) determines it, not restricted to text.

**mode** (`EncodeMode`, default `OneHot`)

`OneHot` or `Ordinal`, as described above.

**options** (`const EncodeOptions&`)

- **`prefix`** (`std::string`, default empty, `OneHot` only): prefix for each new
  indicator column's name. Leave empty to default to `"{feature}_"`.
- **`drop_first`** (`bool`, default `false`, `OneHot` only): omit the indicator column
  for the first-encountered distinct value. Useful when you specifically need
  `k - 1` indicator columns for `k` categories (avoiding the "dummy variable trap" of
  perfectly collinear indicators expected by some downstream linear models).
- **`sort_levels`** (`bool`, both modes): `false` (the default) orders distinct values
  by first appearance in the frame; `true` sorts them lexicographically instead. This
  determines both the indicator-column order in `OneHot` mode and the code assignment
  in `Ordinal` mode.
- **`ordered`** (`bool`, default `false`, `Ordinal` only): forwarded directly to
  [`factor()`](factor.md)'s own `ordered` flag.

## Returns

`DataFrame`
    A new frame with `feature` replaced: by its indicator columns (`OneHot`, inserted
    at `feature`'s original position, expanding the frame by `level_count - 1` columns,
    or `level_count - 2` with `drop_first`) or by a single `Int64` code column
    (`Ordinal`, same column count as before). Every other feature is unchanged.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

One-hot encode a categorical feature with the defaults, including a missing value.

<!-- example: table/reference/dataframe/encode_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  // The last row's city is missing; construct that NULL cell directly via an
  // explicit companion Bool validity Series (see count.md).
  auto city_valid = pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool);

  auto customers = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", ""}), city_valid)},
      {"score", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  std::cout << customers; std::cout << "\n";
  auto one_hot = customers.encode("city");
  std::cout << one_hot; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    city    score
--------------------------
0    | 1     Accra   10   
1    | 2     Tema    20   
2    | 3     Accra   30   
3    | 4     Kumasi  40   
4    | 5     NULL    50   
--------------------------
[5 cs x 3 feat]
=========================================================
     | id    city_Accra  city_Tema  city_Kumasi  score
---------------------------------------------------------
0    | 1     true         false       false         10   
1    | 2     false        true        false         20   
2    | 3     true         false       false         30   
3    | 4     false        false       true          40   
4    | 5     NULL         NULL        NULL          50   
---------------------------------------------------------
[5 cs x 5 feat]
```
<!-- /example -->

### Example 2

Drop the first indicator column to avoid the dummy-variable trap.

<!-- example: table/reference/dataframe/encode_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool);
  auto customers = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", ""}), city_valid)},
      {"score", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  EncodeOptions drop_opts;
  drop_opts.drop_first = true;

  auto reduced = customers.encode("city", EncodeMode::OneHot, drop_opts);
  std::cout << reduced; std::cout << "\n";
  return 0;
}
```

Output

```text
============================================
     | id    city_Tema  city_Kumasi  score
--------------------------------------------
0    | 1     false       false         10   
1    | 2     true        false         20   
2    | 3     false       false         30   
3    | 4     false       true          40   
4    | 5     NULL        NULL          50   
--------------------------------------------
[5 cs x 4 feat]
```
<!-- /example -->

### Example 3

Ordinal mode: integer codes in place of the text, rather than new columns.

<!-- example: table/reference/dataframe/encode_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool);
  auto customers = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", ""}), city_valid)},
      {"score", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  auto ordinal = customers.encode("city", EncodeMode::Ordinal);
  std::cout << ordinal; std::cout << "\n";
  return 0;
}
```

Output

```text
========================
     | id    city  score
------------------------
0    | 1     0     10   
1    | 2     1     20   
2    | 3     0     30   
3    | 4     2     40   
4    | 5     NULL  50   
------------------------
[5 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/encode_4.cpp -->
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
    auto r = df.encode("nope");
    std::cout << "encode: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::encode: unknown feature 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/encode_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto city_valid = pluss::make_series({true, true, true, true, false}, pluss::ScalarType::Bool);
  auto customers = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3, 4, 5}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", ""}), city_valid)},
      {"score", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  DataFrame bad;
  try {
    auto ordinal = bad.encode("city", EncodeMode::Ordinal);
  } catch (const pluss::Error& e) {
    std::cout << "encode: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
encode: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::factor`](factor.md): the lower-level label-encoding primitive
  `encode()`'s `Ordinal` mode wraps, returning both codes and the level list
  separately rather than a modified frame.
- [`DataFrame::cast`](cast.md): change a feature's dtype or payload kind outright,
  for conversions that aren't about categorical levels at all.
- [`DataFrame::bucketize`](bucketize.md): turn a *continuous* numeric feature into a
  small number of discrete bucket codes, upstream of a categorical encoding.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duplicated.html">
    <span class="label">Previous</span>
    <span class="title">duplicated</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>

