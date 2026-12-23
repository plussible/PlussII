<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9d3ec457e720 -->

# DataFrame::astype

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::astype(pluss::ScalarType dtype)
DataFrame DataFrame::astype(pluss::RangeView<std::pair<std::string_view, pluss::ScalarType>> feature_dtypes)
DataFrame DataFrame::astype(std::initializer_list<std::pair<std::string_view, pluss::ScalarType>> feature_dtypes)
```

## What It Does

Casts feature(s) to new scalar dtypes — the typed conversion surface for turning
imported or computed columns into the representation later code actually needs —
normalizing a column that arrived as `float64` but is really integer counts,
converting a 0/1 numeric flag into a proper boolean before it's used in filtering, or
tightening precision once a computation is done and the extra headroom is no longer
needed.

Two shapes are offered depending on whether every feature on the current frame shares
one target dtype or each needs its own:

- **Shared-dtype overload** (`dtype` alone): cast **every** feature currently on the
  frame to the same target dtype in one call. `astype()` carries no feature selector
  of its own — narrow to the specific column(s) first with
  [`features()`](features.md) when only some columns should change:
  `raw.features({"passed"}).astype(pluss::ScalarType::Bool)`.
- **Mapping overload** (`feature_dtypes`, a list or initializer-list of
  `(feature_name, dtype)` pairs): cast named features on the *current* frame to their
  own dtype, when the targets differ feature by feature — this overload still names
  features explicitly, since it needs a distinct dtype per name.

Either way, `astype()` returns a new frame; for the shared-dtype overload, that new
frame contains only whatever features were on the current (possibly narrowed) frame
when you called it — see the Notes below for recombining a narrowed cast back into
the full original frame.

- Use the shared-dtype overload (`astype(dtype)`) — narrowed to the target feature(s)
  with [`features()`](features.md) first — when several features should land on the
  same target dtype; use the mapping overload
  (`astype({{"a", dtype_a}, {"b", dtype_b}})`) directly on the full frame when each
  feature needs its own dtype.
- This method returns a new frame; it does not mutate the current `DataFrame` in place.
- The shared-dtype overload has no feature selector of its own and always casts
  *every* feature on the current frame — the result of a `features()`-narrowed call
  contains only the narrowed feature(s). Recombine with [`update()`](update.md) (as in
  Example 1) if the untouched features need to survive alongside the cast.
- Casting does not validate that the conversion is lossless — casting a `Float64` column
  with fractional values to `Int64` truncates, the same way a `static_cast<int>` would.
  Confirm the source values are already integral before casting for cleanliness rather
  than for rounding.
- For casting an entire feature onto a different *payload family* (for example forcing a
  numeric-looking column onto the `Note` text family before string operations), see
  [`cast()`](cast.md) instead — `astype()` changes the scalar dtype within a feature's
  existing payload family, not the family itself. `cast()`'s `CastSpec` overload accepts a
  `ShelfCastTarget` (e.g. `ShelfCastTarget::Note`) for exactly that purpose.

## Parameters

**dtype** (`pluss::ScalarType`)

Shared target scalar dtype applied to every feature on the current frame. Common
choices include `pluss::ScalarType::Bool`, `pluss::ScalarType::Int64`, and
`pluss::ScalarType::Float64`. Pick the narrowest dtype that still matches what
downstream code plans to do with the column — casting to `Bool` too early can throw
away information a later filter still needed as a raw number, for instance.

**feature_dtypes** (`pluss::RangeView<std::pair<std::string_view, pluss::ScalarType>>` /
`std::initializer_list<std::pair<std::string_view, pluss::ScalarType>>`)

A collection of `(feature_name, dtype)` pairs for mixed casting, one target dtype per
named feature. Use this overload once the shared-dtype overload is no longer
expressive enough — for example casting an ID column to `Int64` while casting a flag
column to `Bool` in the same call. Features not named here are left unchanged.

## Returns

`DataFrame`
    A new frame with the requested feature casts applied. Under the mapping overload,
    features not named in `feature_dtypes` are preserved unchanged, including their
    original dtype. Under the shared-dtype overload, the result contains exactly the
    features that were present on the (possibly `features()`-narrowed) frame the call
    was made on.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Cast one selected feature to a shared target dtype by narrowing with [`features()`](features.md) first, then merge the cast column back into the full frame with [`update()`](update.md).

<!-- example: table/reference/dataframe/astype_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");

  auto passed_bool = raw.features({"passed"}).astype(pluss::ScalarType::Bool);
  std::cout << passed_bool; std::cout << "\n";
  auto out = raw.update(passed_bool);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | passed
-------------
0    | true  
1    | false 
2    | true  
-------------
[3 cs x 1 feat]
=========================
     | student_id  passed
-------------------------
0    | 101         1     
1    | 102         0     
2    | 103         1     
-------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Cast several features to different dtypes in one call.

<!-- example: table/reference/dataframe/astype_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");

  auto out = raw.astype({
      {"student_id", pluss::ScalarType::Int64},
      {"passed",     pluss::ScalarType::Bool},
  });
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | student_id  passed
-------------------------
0    | 101         true  
1    | 102         false 
2    | 103         true  
-------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Name a feature that doesn't exist on the frame, to see `features()` throw before `astype()` is ever reached.

<!-- example: table/reference/dataframe/astype_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");
  try {
    auto out = raw.features({"not_a_column"}).astype(pluss::ScalarType::Bool);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::features: unknown column 'not_a_column'
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/astype_4.cpp -->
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
    auto r = df.astype({{"nope", pluss::ScalarType::Float64}});
    std::cout << "astype: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::cast: unknown feature 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/astype_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"student_id", pluss::make_series({101.0, 102.0, 103.0})},
      {"passed",     pluss::make_series({1.0, 0.0, 1.0})},
  }).title("raw");
  DataFrame bad;
  try {
    auto out = bad.astype({
        {"student_id", pluss::ScalarType::Int64},
        {"passed",     pluss::ScalarType::Bool},
    });
  } catch (const pluss::Error& e) {
    std::cout << "astype: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
astype: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::cast`](cast.md): the broader casting route — change a feature's payload
  family (`Series`/`Note`/etc.), not just its scalar dtype within the current family.
- [`Shelf::astype`](../shelf/astype.md): cast one shelf directly outside a frame.
- [`DataFrame::features`](features.md): narrow the frame to the feature(s) the
  shared-dtype overload should cast.
- [`DataFrame::update`](update.md): merge a narrowed, cast-only result back into the
  full original frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="assign.html">
    <span class="label">Previous</span>
    <span class="title">assign</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>

