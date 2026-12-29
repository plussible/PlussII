<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a20b0245063c -->

# DataFrame::atanh

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::atanh() const
```

## What It Does

Applies the inverse hyperbolic tangent, `atanh(x) = ½ ln((1 + x) / (1 − x))`, to every element. It is defined for `-1 < x < 1`. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/atanh.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- `-1` and `1` give `-Inf` and `Inf`; a value outside that range gives `NaN`. It never throws on a value outside the function's domain.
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

Inverse hyperbolic tangents of values inside the open interval. A text column rides along unchanged.

<!-- example: table/reference/dataframe/atanh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-0.5, 0.0, 0.5, 0.9}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.atanh());
  return 0;
}
```

Output

```text
==========================
     | x              name
--------------------------
0    | -0.5493061443  a   
1    |  0             b   
2    |  0.5493061443  c   
3    |  1.47221949    d   
--------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/atanh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{0, 0, 0, 1}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.atanh());
  return 0;
}
```

Output

```text
===========
     | n   
-----------
0    | 0   
1    | 0   
2    | NULL
3    | inf 
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

The ends of the interval give infinity and a value beyond them gives `NaN`.

<!-- example: table/reference/dataframe/atanh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-1.0, 0.0, 1.0, 2.0}))},
  });
  out.writeln(data.atanh());
  return 0;
}
```

Output

```text
===========
     | edge
-----------
0    | -inf
1    |  0  
2    |  inf
3    |  NaN
-----------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/atanh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().atanh());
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

- [`tanh`](tanh.md): the function this one inverts
