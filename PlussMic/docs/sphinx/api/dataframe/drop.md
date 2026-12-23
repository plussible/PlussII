<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ab0dee9a35dc -->

# DataFrame::drop

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::drop(pluss::RangeView<std::string_view> names) const

template <class NameRange>
DataFrame DataFrame::drop(const NameRange& names) const
```

## What It Does

Removes one or more features by name and keeps the remaining frame — same cases, same
case labels, same values — otherwise unchanged. `drop()` is a pure schema operation: it
never removes rows, and it never touches the values of any feature that survives.

Conceptually, `drop()` is the complement of [`features()`](features.md): where
`features({...})` names the columns you want to *keep*, `drop({...})` names the columns
you want to *remove*, with every unmentioned feature carried forward automatically. Reach
for whichever reads more naturally at the call site — dropping two columns from a
twenty-column frame is much shorter to write as a `drop()` than as a `features()` list of
the other eighteen.

- `drop()` works on feature names, never on case labels — there is no row-dropping
  overload hiding behind this method. To remove rows, see
  [`dropnull()`](dropnull.md) (rule-based, missing-value driven) or
  [`filter()`](filter.md) (condition-based).
- The current case axis is preserved exactly; only the feature set changes.
- The surviving features keep their original left-to-right order — `drop()` does not
  re-sort the schema based on the order names were passed in `names`.
- Dropping a name that doesn't exist on the frame is a programming error, not a silent
  no-op; confirm the name is spelled exactly as it appears in
  [`features()`](features.md) if a drop unexpectedly leaves a column in place.

## Parameters

**names** (`pluss::RangeView<std::string_view>`)

Feature names to remove. Pass one or more names in any order — order in the argument
list has no effect on the result. Every remaining feature keeps its original
left-to-right position in the schema; `drop()` does not reorder or re-sort what's left.
Any container of `std::string_view`-convertible names (`std::vector<std::string>`,
`std::set<std::string>`, and similar) works too, via a generic template overload — not
just a braced list or an explicit `RangeView`.

## Returns

`DataFrame`
    A new frame containing every unselected feature, in its original row alignment and
    original left-to-right feature order. The case axis (row labels) is preserved exactly
    as it was on the source frame.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Drop one feature and preserve the case axis.

<!-- example: table/reference/dataframe/drop_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto labeled = DataFrame({
      {"city",   pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"})},
      {"region", pluss::make_note({"south", "south", "middle", "north"})},
      {"units",  pluss::make_series({10.0, 7.0, 12.0, 5.0})},
      {"price",  pluss::make_series({3.0, 4.0, 2.5, 5.0})},
  }).labels().set(pluss::make_note({"A100", "B200", "B200", "D400"}));

  auto out = labeled.drop({"region"});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | city    units  price
---------------------------
A100 | Accra   10     3    
B200 | Tema    7      4    
B200 | Kumasi  12     2.5  
D400 | Tamale  5      5    
---------------------------
[4 cs x 3 feat]
```
<!-- /example -->

### Example 2

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/drop_2.cpp -->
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
    auto r = df.drop({"nope"});
    std::cout << "drop: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::drop: unknown column 'nope'
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/drop_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto labeled = DataFrame({
      {"city",   pluss::make_note({"Accra", "Tema", "Kumasi", "Tamale"})},
      {"region", pluss::make_note({"south", "south", "middle", "north"})},
      {"units",  pluss::make_series({10.0, 7.0, 12.0, 5.0})},
      {"price",  pluss::make_series({3.0, 4.0, 2.5, 5.0})},
  }).labels().set(pluss::make_note({"A100", "B200", "B200", "D400"}));
  DataFrame bad;
  try {
    auto out = bad.drop({"region"});
  } catch (const pluss::Error& e) {
    std::cout << "drop: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
drop: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::features`](features.md): the complementary operation — name what to
  *keep* rather than what to remove.
- [`DataFrame::dropnull`](dropnull.md): remove rows based on missingness, rather than
  removing whole columns.
- [`DataFrame::rename`](rename.md): change a feature's name instead of removing it.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="div.html">
    <span class="label">Previous</span>
    <span class="title">div</span>
  </a>
  <a class="next-link" href="drop_duplicates.html">
    <span class="label">Next</span>
    <span class="title">drop_duplicates</span>
  </a>
</div>

