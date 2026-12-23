<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4d73c05d3bfd -->

# DataFrame::reorder

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::reorder(pluss::RangeView<std::string_view> names) const
DataFrame DataFrame::reorder(const ReorderSpec& spec) const
DataFrame DataFrame::reorder(pluss::RangeView<ReorderSpec> specs) const
DataFrame DataFrame::reorder(std::initializer_list<ReorderSpec> specs) const
```

## What It Does

Moves one or more named features into a new relative position, while every other
feature keeps its current relative order — without having to restate the frame's
entire column list the way [`features()`](features.md) reordering would. There are
two ways to describe a move:

- A plain list of names (`reorder({"city"})`) moves those features together to the
  **front**, preserving their relative order among themselves and the relative order
  of everything else. This is shorthand for a single `ReorderSpec` with
  `placement = Front`.
- A `ReorderSpec` (or several, applied left to right) supports front, back, before-an-
  anchor, or after-an-anchor placement, and can select the features to move either by
  an explicit name list or by a regex pattern matched against every feature name.

Each `ReorderSpec` in a multi-spec sequence sees the column order left behind by the
previous spec — later specs can reference columns by name regardless of where an
earlier spec moved them.

- `reorder({"a", "b"})` moves `"a"` and `"b"` together to the front, preserving the
  relative order of every other feature — it does not mean "replace the entire
  feature order with just these two."
- `ReorderSpec::move_regex(pattern)` selects every feature whose name matches
  `pattern` (ECMAScript regex), instead of naming them explicitly — useful when
  moving a family of similarly-named columns (for example, `move_regex("^col_2[1-4]$")`).
- Every feature named in a `ReorderSpec` must exist exactly once across the frame; an
  unknown name, a duplicate within one spec, or a `before`/`after` anchor that is
  itself one of the moved features throws.

## Parameters

**names** (`pluss::RangeView<std::string_view>`)

Feature names to move together to the front, preserving their relative order among
themselves and the relative order of every untouched feature. Shorthand for a single
front-placement `ReorderSpec`.

**spec** / **specs** (`ReorderSpec` / a range or list of `ReorderSpec`)

One or more move instructions, each built via `ReorderSpec::move(...)` or
`ReorderSpec::move_regex(...)` and a placement (`.first()`, `.last()`,
`.before(anchor)`, `.after(anchor)`). Several specs are applied in the exact order
given, each seeing the previous spec's resulting order.

## Returns

`DataFrame`
    A new frame with the moved feature(s) repositioned as described; every untouched
    feature keeps its relative order (values, dtypes, and case labels are unchanged).

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Move one feature to sit immediately after a named anchor.

<!-- example: table/reference/dataframe/reorder_1.cpp -->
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

  auto spec = DataFrame::ReorderSpec::move("sales").after("city");
  auto reordered = orders.reorder(spec);
  std::cout << reordered; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    city    sales
--------------------------
0    | 1     Accra   100  
1    | 2     Tema    120  
2    | 3     Kumasi  90   
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Apply a multi-step reorder plan, where each step sees the previous step's result.

<!-- example: table/reference/dataframe/reorder_2.cpp -->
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
  using Move = DataFrame::ReorderSpec;
  std::vector<Move> plan{
      Move::move({"city", "sales"}).first(),
      Move::move("id").after("sales"),
  };
  auto out = orders.reorder(plan);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | city    sales  id  
--------------------------
0    | Accra   100    1   
1    | Tema    120    2   
2    | Kumasi  90     3   
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

Move a subset of features to the front using the plain-name-list shorthand.

<!-- example: table/reference/dataframe/reorder_3.cpp -->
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
  auto front_moved = orders.reorder({"city"});
  std::cout << front_moved; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | city    id    sales
--------------------------
0    | Accra   1     100  
1    | Tema    2     120  
2    | Kumasi  3     90   
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/reorder_4.cpp -->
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
    auto r = df.reorder({"nope"});
    std::cout << "reorder: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::reorder unknown column 'nope'
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/reorder_5.cpp -->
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
    auto front_moved = bad.reorder({"city"});
  } catch (const pluss::Error& e) {
    std::cout << "reorder: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
reorder: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::place`](place.md): move (or insert) exactly one feature relative to
  one anchor, a lighter-weight alternative when only a single feature needs to move.
- [`DataFrame::features`](features.md): select or drop features outright, rather than
  just reordering them.
- [`DataFrame::rename`](rename.md): change feature names, a distinct operation from
  reordering them.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rename_.html">
    <span class="label">Previous</span>
    <span class="title">rename_</span>
  </a>
  <a class="next-link" href="repeated.html">
    <span class="label">Next</span>
    <span class="title">repeated</span>
  </a>
</div>

