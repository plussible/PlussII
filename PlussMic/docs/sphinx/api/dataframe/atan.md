<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 870faada6f9a -->

# DataFrame::atan

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::atan() const
```

## What It Does

Applies the inverse tangent, in radians, to every element. The result lies between −π/2 and π/2. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/atan.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Every real number has a result; very large values approach ±π/2.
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

Inverse tangents of a few values. A text column rides along unchanged.

<!-- example: table/reference/dataframe/atan_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-1.0, 0.0, 1.0, 10.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.atan());
  return 0;
}
```

Output

```text
==========================
     | x              name
--------------------------
0    | -0.7853981634  a   
1    |  0             b   
2    |  0.7853981634  c   
3    |  1.471127674   d   
--------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/atan_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.atan());
  return 0;
}
```

Output

```text
===================
     | n           
-------------------
0    | 0           
1    | 0.7853981634
2    | NULL        
3    | 1.249045772 
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Very large values approach the ends of the range.

<!-- example: table/reference/dataframe/atan_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-1000000000.0, 0.0, 1000000000.0}))},
  });
  out.writeln(data.atan());
  return 0;
}
```

Output

```text
===================
     | edge        
-------------------
0    | -1.570796326
1    |  0          
2    |  1.570796326
-------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/atan_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().atan());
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

- [`tan`](tan.md): the function this one inverts
