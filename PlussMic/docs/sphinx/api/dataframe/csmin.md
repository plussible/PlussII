<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1eb390941bc6 -->

# DataFrame::csmin

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::csmin(Axis axis = Axis::Case, bool skipnull = true) const
```

## What It Does

Reports *where* each numeric feature's minimum value occurs, not the minimum value
itself — the argmin-style companion to [`min()`](min.md), and the mirror of
[`csmax()`](csmax.md). The returned `Shelf` always holds label strings (case labels or
feature names), never numeric values, so it always prints with `ptype: Note`.

- `csmin()` always returns label strings, never the numeric minimum itself — reach for
  [`min()`](min.md) when the value is what you want, and `csmin()` when you want to
  know where it came from.
- The two axes produce results with different lengths and different label kinds: one
  entry per feature (`Axis::Case`) or one entry per case (`Axis::Feature`) — do not
  assume the result lines up positionally with the source frame's rows.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Direction to search along:

- `Axis::Case` (the default): for each numeric feature, find which *case* holds that
  feature's minimum value. The result has one entry per numeric feature, labeled by
  feature name.
- `Axis::Feature`: for each case, find which *feature* holds that row's minimum value.
  The result has one entry per case, labeled by the source frame's case labels.

**skipnull** (`bool`, default `true`)

Missing-value policy while searching for the minimum.

## Returns

`Shelf`
    A `Note`-typed label shelf: case labels (`Axis::Case`) or feature names
    (`Axis::Feature`), one per participating numeric feature or case respectively.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default axis: for each feature, which case holds its minimum.

<!-- example: table/reference/dataframe/csmin_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto regions = DataFrame({
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));

  std::cout << regions; std::cout << "\n";
  auto trough_case = regions.csmin();
  std::cout << trough_case; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | sales  cost
------------------
q1   | 100    60  
q2   | 120    80  
q3   | 90     95  
------------------
[3 cs x 2 feat]
sales  q3
 cost  q1
ptype: Note
```
<!-- /example -->

### Example 2

`Axis::Feature`: for each case, which feature holds the smaller value.

<!-- example: table/reference/dataframe/csmin_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = DataFrame({
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));
  auto trough_feature = regions.csmin(Axis::Feature);
  std::cout << trough_feature; std::cout << "\n";
  return 0;
}
```

Output

```text
q1  cost
q2  cost
q3  sales
ptype: Note
```
<!-- /example -->

### Example 3

`skipnull = false`: a single missing value anywhere in a feature poisons that feature's whole result to `NULL`, even though the same feature still finds a perfectly good minimum among its non-null cells under the default `skipnull = true`.

<!-- example: table/reference/dataframe/csmin_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions2 = DataFrame({
      {"sales", Shelf(pluss::make_series({100.0, 0.0, 90.0}), pluss::make_series(std::vector<bool>{true, false, true}))},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));

  auto trough_skip = regions2.csmin(Axis::Case, true);
  std::cout << trough_skip; std::cout << "\n";

  auto trough_no_skip = regions2.csmin(Axis::Case, false);
  std::cout << trough_no_skip; std::cout << "\n";
  return 0;
}
```

Output

```text
sales  q3
 cost  q1
ptype: Note

sales  NULL
 cost  q1
ptype: Note
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/csmin_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = DataFrame({
      {"sales", pluss::make_series({100.0, 120.0, 90.0})},
      {"cost",  pluss::make_series({60.0, 80.0, 95.0})},
  }, pluss::make_note({"q1", "q2", "q3"}));
  DataFrame bad;
  try {
    auto trough_feature = bad.csmin(Axis::Feature);
  } catch (const pluss::Error& e) {
    std::cout << "csmin: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
csmin: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::csmax`](csmax.md): the same lookup for the maximum instead of the
  minimum.
- [`DataFrame::min`](min.md): the numeric minimum value itself, instead of where it
  occurs.
- [`DataFrame::cummin`](cummin.md): a running minimum per case, instead of a single
  argmin lookup.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="csmax.html">
    <span class="label">Previous</span>
    <span class="title">csmax</span>
  </a>
  <a class="next-link" href="cummax.html">
    <span class="label">Next</span>
    <span class="title">cummax</span>
  </a>
</div>

