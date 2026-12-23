<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b3018e8d20b9 -->

# DataFrame::fillneginf

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::fillneginf(double value) const

DataFrame DataFrame::fillneginf(double value, pluss::RangeView<std::string_view> features) const

template <class NameRange>
template <class NameRange> DataFrame DataFrame::fillneginf(double value, const NameRange& features) const
```

## What It Does

Returns the same structure with every -inf cell replaced by `value`. The shape does not change: nothing is removed, only replaced.

Here is what `fillneginf(value)` does to each kind of cell:

| A cell holding | After `fillneginf(value)` |
|---|---|
| An ordinary number (`1`, `5`) | unchanged |
| `NaN` | unchanged |
| `+inf` | unchanged |
| `-inf` | `value` |
| `NULL` (missing) | `NULL` (unchanged) |

A missing cell is never filled by this method, because a missing cell holds no -inf to replace; use `fillnull` for that.

`DataFrame` applies the one-dimensional rule of [`Shelf`](../shelf/fillneginf.md) to its numeric features. Features of the same numeric type are processed together in one batch, so the cost grows with the amount of data, not with the number of features.

- `NULL` is **not** `NaN`: this method does not look at the validity mask. `dropnull` / `fillnull` handle missing cells; `dropinvalid` / `fillinvalid` handle all three kinds at once.
- Data whose type cannot hold `NaN` or an infinity (integers, booleans, text, timestamps, durations) is never affected: it has none to find, so it is reported as having none, kept whole, and left unchanged.
- `features` accepts a brace list of names (`{"a", "b"}`), a `std::vector<std::string>` or any other range of names. An unknown name throws a `pluss::Error`.
- A `Timeline`'s "not a time" (`NaT`) is a separate thing from `NaN`: it is asked about with `isnat`, never with this method.
- Printing keeps the kinds apart: `head()`, `tail()` and `std::cout` show `NULL`, `NaN`, `inf` and `-inf`, and a PlussView window shows `NULL` on a red background and `NAN`, `INF` and `-INF` on a neutral one.

## Parameters

**value** (`double`)

    The number written into every matching cell.

**features** (range of names, optional)

    The features to look at. Omitted or empty means every feature. Other features are left as they are.

## Returns

`DataFrame`
    A frame of the same shape; the matching cells of the selected numeric features hold `value`. Other features are untouched.

## Errors

Raises `pluss::Error` when a feature name is not in the frame; or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Replace every -inf with `-1000.0`.

<!-- example: table/reference/dataframe/fillneginf_1.cpp -->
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

  auto out = x.fillneginf(-1000.0);
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
==================
     | a      b   
------------------
0    |  1     10  
1    |  NaN   NaN 
2    |  inf   NaN 
3    | -1000  40  
4    | NULL   50  
5    |  5     60  
------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 2

A fill never invents a value for a missing cell.

<!-- example: table/reference/dataframe/fillneginf_2.cpp -->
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

  auto out = x.fillneginf(-1000.0);
  auto still_null = out.isnull();
  std::cout << out << "\n";
  std::cout << "isnull\n";
  std::cout << still_null << "\n";
  return 0;
}
```

Output

```text
==================
     | a      b   
------------------
0    |  1     10  
1    |  NaN   NaN 
2    |  inf   NaN 
3    | -1000  40  
4    | NULL   50  
5    |  5     60  
------------------
[6 cs x 2 feat]
isnull
===================
     | a      b    
-------------------
0    | false  false
1    | false  false
2    | false  false
3    | false  false
4    | true   false
5    | false  false
-------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 3

Give each kind its own value by chaining the fills.

<!-- example: table/reference/dataframe/fillneginf_3.cpp -->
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

  auto out = x.fillnull(0.0).fillnan(-1.0).fillposinf(100.0).fillneginf(-100.0);
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    |  1     10 
1    | -1    -1  
2    |  100  -1  
3    | -100   40 
4    |  0     50 
5    |  5     60 
-----------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 4

Fill one feature only.

<!-- example: table/reference/dataframe/fillneginf_4.cpp -->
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

  auto out = x.fillneginf(-1000.0, {"a"});
  std::cout << out << "\n";
  return 0;
}
```

Output

```text
==================
     | a      b   
------------------
0    |  1     10  
1    |  NaN   NaN 
2    |  inf   NaN 
3    | -1000  40  
4    | NULL   50  
5    |  5     60  
------------------
[6 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: a feature name that is not in the frame.

<!-- example: table/reference/dataframe/fillneginf_5.cpp -->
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
    auto r = df.fillneginf(0.0, {"nope"});
    std::cout << "fillneginf: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::fillneginf: unknown feature 'nope'
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/fillneginf_6.cpp -->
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
  DataFrame bad;
  try {
    auto out = bad.fillneginf(-1000.0);
  } catch (const pluss::Error& e) {
    std::cout << "fillneginf: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillneginf: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::isneginf`](isneginf.md)
- [`DataFrame::dropneginf`](dropneginf.md)
- [`DataFrame::fillposinf`](fillposinf.md)
- [`DataFrame::fillinf`](fillinf.md)
- [`Shelf::fillneginf`](../shelf/fillneginf.md): the one-dimensional rule this type delegates to.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnan.html">
    <span class="label">Previous</span>
    <span class="title">fillnan</span>
  </a>
  <a class="next-link" href="fillnull.html">
    <span class="label">Next</span>
    <span class="title">fillnull</span>
  </a>
</div>

