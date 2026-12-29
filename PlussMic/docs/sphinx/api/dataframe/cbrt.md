<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 52c3dccffe3d -->

# DataFrame::cbrt

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::cbrt() const
```

## What It Does

Applies the cube root to every element. Unlike a power with the exponent `1/3`, it accepts a negative number and keeps its sign, so the cube root of `-8` is `-2`. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/cbrt.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Zero gives 0; a `NaN` input gives `NaN`.
- A missing value stays missing.
- A feature that is not a number is kept as it is.

## Parameters

None.

## Returns

A new `DataFrame` with the same features and the same length. The original is unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value.

## Practical Examples

Checklist: two kinds of feature (Example 1), whole numbers with a missing value (Example 2), the edge of the domain (Example 3), a frame without a value that is refused (Example 4).

### Example 1

Cube roots of perfect cubes. A text column rides along unchanged.

<!-- example: table/reference/dataframe/cbrt_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-27.0, -8.0, 0.0, 8.0, 27.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d", "e"}))},
  });
  out.writeln(data.cbrt());
  return 0;
}
```

Output

```text
=================
     | x     name
-----------------
0    | -3    a   
1    | -2    b   
2    |  0    c   
3    |  2    d   
4    |  3    e   
-----------------
[5 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/cbrt_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 8, 64, 65}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.cbrt());
  return 0;
}
```

Output

```text
==================
     | n          
------------------
0    | 1          
1    | 2          
2    | NULL       
3    | 4.020725759
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A negative number has a real cube root, and the result is not a whole number when the input is not a cube.

<!-- example: table/reference/dataframe/cbrt_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-10.0, 0.0, 2.0}))},
  });
  out.writeln(data.cbrt());
  return 0;
}
```

Output

```text
==================
     | edge       
------------------
0    | -2.15443469
1    |  0         
2    |  1.25992105
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/cbrt_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().cbrt());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pow`](pow.md): a power with any exponent
