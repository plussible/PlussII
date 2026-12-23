<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fb8cfdd9a124 -->

# DataFrame::dropposinf

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::dropposinf(pluss::RangeView<std::string_view> features = {}, bool all = false) const

template <class NameRange>
template <class NameRange> DataFrame DataFrame::dropposinf(const NameRange& features, bool all = false) const
```

## What It Does

Removes every row that holds `+inf` and returns the rest, in their original order. Nothing is repaired or replaced: the offending rows are simply taken out.

The cells of the other kinds are left exactly as they were. Here is what `dropposinf()` does to each kind of cell:

| A cell holding | After `dropposinf()` |
|---|---|
| An ordinary number (`1`, `5`) | kept |
| `NaN` | kept |
| `+inf` | removed |
| `-inf` | kept |
| `NULL` (missing) | kept |

It is the exact counterpart of the matching `is...` method: `x.dropposinf()` keeps the positions where `x.isposinf()` is `false`.

`DataFrame` applies the one-dimensional rule of [`Shelf`](../shelf/dropposinf.md) to its numeric features. Features of the same numeric type are processed together in one batch, so the cost grows with the amount of data, not with the number of features.

- `NULL` is **not** `NaN`: this method does not look at the validity mask. `dropnull` / `fillnull` handle missing cells; `dropinvalid` / `fillinvalid` handle all three kinds at once.
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- Statistics skip `NULL` cells and **do not** skip `NaN`: a `NaN` makes `sum()`, `mean()`, `min()`, `max()`, `median()` and `std()` of its column `NaN`, and `count()` counts it as a value. An infinity propagates the way arithmetic says it should (`sum` of a column holding `+inf` is `+inf`). Use `dropnan()` (or `dropinvalid()`) first when a statistic should ignore them.
- `features` accepts a brace list of names (`{"a", "b"}`), a `std::vector<std::string>` or any other range of names. An unknown name throws a `pluss::Error`.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

**features** (range of names, optional)

    The features to look at. Omitted or empty means every feature. Only these features decide which rows are removed.

**all** (`bool`, default `false`)

    `false`: a row is removed when **any** selected feature holds the targeted kind. `true`: a row is removed only when **every** selected feature does (a selected feature that cannot hold the kind never matches).

## Returns

`DataFrame`
    A new frame holding the rows that were kept, with every feature present. Case labels follow their rows.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Remove the rows that hold +inf.

<!-- example: table/reference/dataframe/dropposinf_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto out = x.dropposinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    |  1    10  
1    |  NaN  NaN 
3    | -inf  40  
4    | NULL  50  
5    |  5    60  
-----------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

`dropnull` and `dropposinf` remove different things.

<!-- example: table/reference/dataframe/dropposinf_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto without_missing = x.dropnull();
  auto without_this = x.dropposinf();
  std::cout << "dropnull\n";
  std::cout << without_missing << "\n";
  std::cout << "dropposinf\n";
  std::cout << without_this << "\n";
  return 0;
}
```

Output

```text
dropnull
=================
     | a     b   
-----------------
0    |  1    10  
1    |  NaN  NaN 
2    |  inf  NaN 
3    | -inf  40  
5    |  5    60  
-----------------
[5 cs x 2 feat]
dropposinf
=================
     | a     b   
-----------------
0    |  1    10  
1    |  NaN  NaN 
3    | -inf  40  
4    | NULL  50  
5    |  5    60  
-----------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 3

Data with nothing to remove comes back unchanged.

<!-- example: table/reference/dataframe/dropposinf_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))},
  });

  auto out = x.dropposinf();
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     10  
1    | 2     20  
2    | 3     30  
3    | 4     40  
4    | 5     50  
5    | 6     60  
-----------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 4

Decide by one feature only.

<!-- example: table/reference/dataframe/dropposinf_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto out = x.dropposinf({"a"});
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    |  1    10  
1    |  NaN  NaN 
3    | -inf  40  
4    | NULL  50  
5    |  5    60  
-----------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 5

`all = true`: drop a row only when every selected feature holds the targeted kind.

<!-- example: table/reference/dataframe/dropposinf_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  auto values = pluss::make_series({1.0, nan, inf, -inf, 0.0, 5.0});
  auto present = pluss::make_series(std::vector<bool>{true, true, true, true, false, true});
  auto x = DataFrame({
      {"a", Shelf(values, present)},
      {"b", Shelf(pluss::make_series({10.0, nan, nan, 40.0, 50.0, 60.0}))},
  });

  auto out = x.dropposinf({"a", "b"}, true);
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    |  1    10  
1    |  NaN  NaN 
2    |  inf  NaN 
3    | -inf  40  
4    | NULL  50  
5    |  5    60  
-----------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/dropposinf_6.cpp -->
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
    auto r = df.dropposinf({"nope"});
    std::cout << "dropposinf: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::dropposinf: unknown feature 'nope'
```
<!-- /example -->

### Example 7

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/dropposinf_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto x = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))},
      {"b", Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.dropposinf();
  } catch (const pluss::Error& e) {
    std::cout << "dropposinf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
dropposinf: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::isposinf`](isposinf.md)
- [`DataFrame::fillposinf`](fillposinf.md)
- [`DataFrame::dropneginf`](dropneginf.md)
- [`DataFrame::dropinf`](dropinf.md)
- [`Shelf::dropposinf`](../shelf/dropposinf.md): the one-dimensional rule this type delegates to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropnull.html">
    <span class="label">Previous</span>
    <span class="title">dropnull</span>
  </a>
  <a class="next-link" href="dtypes.html">
    <span class="label">Next</span>
    <span class="title">dtypes</span>
  </a>
</div>

