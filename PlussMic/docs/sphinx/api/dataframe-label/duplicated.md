<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1f03515085e9 -->

# DataFrameLabelAccessor::duplicated

[Back to DataFrameLabelAccessor API Reference](../../dataframe_label_accessor_api_reference)

## Signature

```cpp
Shelf DataFrameLabelAccessor::duplicated(bool keep_first = true, bool keep_last = false) const
Shelf DataFrameLabelAccessor::duplicated(pluss::RangeView<std::string_view> names, bool keep_first = true, bool keep_last = false) const
Shelf DataFrameLabelAccessor::duplicated(std::initializer_list<std::string_view> names, bool keep_first = true, bool keep_last = false) const
```

## What It Does

Marks each row `true` if its case-label key has already appeared earlier (or,
with `keep_last = true`, will appear later) among the rows sharing that key —
`false` for the first (or, with `keep_last`, the last) occurrence of every
distinct key, and `false` for any key that never repeats at all. With `names`
given, the key is built from just those levels of a structured frame (still
requires `case_axis_` to be defined); without `names`, the key is the full
flat case-label value.

- `keep_first` and `keep_last` cannot both be `true`.
- The displayed labels alongside the result are always the frame's full case
  labels, even when `names` restricts which levels build the duplicate key.
- Unlike [`repeated()`](repeated.md), a key that occurs more than once still
  has exactly one `false` row (its spared occurrence) here.

## Parameters

**names** (name-only overloads)

Level names to key the duplicate check on, instead of the full case label.
Requires a structured frame.

**keep_first** (`bool`, default `true`)

If `true`, the first occurrence of each repeated key is `false` (not marked
duplicate); every later occurrence is `true`.

**keep_last** (`bool`, default `false`)

If `true`, the *last* occurrence is spared instead; every earlier one is
`true`. Cannot be combined with `keep_first = true`.

## Returns

`Shelf`
    A boolean shelf, one entry per row, `display_name` `"duplicated"`,
    displayed against the case label(s) it was computed from.

## Practical Examples

### Example 1

Mark duplicates on the full case label, with one repeated value.

<!-- example: table/reference/dataframe_label/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().duplicated();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  false
 west  false
 east  true
north  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 2

Key the check on just one level of a structured, multi-level frame.

<!-- example: table/reference/dataframe_label/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto readings = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "east", "west", "west"}))},
       {"city",   Shelf(pluss::make_note({"Boston", "NYC", "LA", "SF"}))},
       {"sales",  Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}))}});
  auto grouped = readings.labels().set(std::vector<std::string_view>{"region", "city"}, true, "/");

  auto out2 = grouped.labels().duplicated(std::vector<std::string_view>{"region"});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
east/Boston  false
   east/NYC  true
    west/LA  false
    west/SF  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

Spare the *last* occurrence instead of the first, with `keep_last = true`.

<!-- example: table/reference/dataframe_label/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  auto out = labeled.labels().duplicated(false, true);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  true
 west  false
 east  false
north  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 4

Pass `keep_first = true` together with `keep_last = true`, to see the call throw.

<!-- example: table/reference/dataframe_label/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame(
      {{"region", Shelf(pluss::make_note({"east", "west", "east", "north"}))},
       {"sales",  Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))}});
  auto labeled = orders.labels().set("region");

  try {
    auto out = labeled.labels().duplicated(true, true);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::duplicated: keep_first and keep_last cannot both be true
```
<!-- /example -->

## See Also

- [`DataFrameLabelAccessor::repeated`](repeated.md): marks **every** occurrence
  of a repeated key `true`, with no spared occurrence.
- [`DataFrameLabelAccessor::drop`](drop.md): row-filter mode built directly on
  this same duplicate/repeated marking.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="drop.html">
    <span class="label">Previous</span>
    <span class="title">drop</span>
  </a>
  <a class="next-link" href="fillnull.html">
    <span class="label">Next</span>
    <span class="title">fillnull</span>
  </a>
</div>

