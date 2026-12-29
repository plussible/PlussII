<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a65dab11aacb -->

# DataFrame::mad

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::mad(Axis axis = Axis::Case, bool skipnull = true) const
```

## What It Does

The median absolute deviation: the median of the distances of every present value from their median. It measures spread like `std`, but one extreme value cannot move it, because a median ignores how far the largest value lies. Missing values are left out first, as in `median`. The result is computed in `Float64`.

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` reduces down each feature, giving one value per feature. `Axis::Feature` reduces across the features of each case, giving one value per case.

**skipnull** (`bool`, default `true`)

True leaves missing values out; false makes the result missing wherever a missing value took part.

## Returns

A `Shelf` of `Float64`: one value for each numeric feature, or one for each case with `Axis::Feature`. Features that are not numbers are left out.

## Errors

Raises `pluss::Error` when the frame has no numeric feature, and when it was declared without a value.

## Practical Examples

Checklist: two number columns (Example 1), the other axis (Example 2), missing values with `skipnull` true and false (Example 3), the refused input (Example 4).

### Example 1

Two numeric features: each is reduced to its median absolute deviation, and the outlier does not move the first.

<!-- example: table/reference/dataframe/mad_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad());
  return 0;
}
```

Output

```text
a  1
b  10
ptype: Series
```
<!-- /example -->

### Example 2

With `Axis::Feature` the deviation is taken across the features of each case.

<!-- example: table/reference/dataframe/mad_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  out.writeln(data.mad(Axis::Feature));
  return 0;
}
```

Output

```text
0  4.5
1  9
2  13.5
3  18
4  25
ptype: Series
```
<!-- /example -->

### Example 3

A missing value is skipped by default; with `skipnull` false it makes its result missing.

<!-- example: table/reference/dataframe/mad_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 100.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}), pluss::make_series(std::vector<bool>{true, true, true, true, false}))},
  });
  out.writeln("skipped:");
  out.writeln(data.mad());
  out.writeln("kept:");
  out.writeln(data.mad(Axis::Case, false));
  return 0;
}
```

Output

```text
skipped:
a  1
b  10
ptype: Series

kept:
a  1
b  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame with no numeric feature has nothing to reduce.

<!-- example: table/reference/dataframe/mad_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"name", Shelf(pluss::make_note({"a", "b"}))},
  });
  try {
    out.writeln(data.mad());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame::mad: no numeric features
```
<!-- /example -->

## See Also

- [`median`](median.md): the middle value this one measures from.
- [`std`](std.md): the spread that extreme values do move.
