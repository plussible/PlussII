<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5efc9b4d5ecb -->

# DataFrame::reciprocal

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::reciprocal() const
```

## What It Does

Returns `1 / x` for every element. It inverts a column without writing a division. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/reciprocal.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Zero gives `Inf` (or `-Inf` for a negative zero); it never throws.
- A whole-number column is read as `Float64`, so the reciprocal of `4` is 0.25, not 0.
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

Reciprocals of a few values. A text column rides along unchanged.

<!-- example: table/reference/dataframe/reciprocal_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({0.5, 2.0, -4.0, 10.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.reciprocal());
  return 0;
}
```

Output

```text
==================
     | x      name
------------------
0    |  2     a   
1    |  0.5   b   
2    | -0.25  c   
3    |  0.1   d   
------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/reciprocal_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{2, 4, 8, 9}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.reciprocal());
  return 0;
}
```

Output

```text
===================
     | n           
-------------------
0    | 0.5         
1    | 0.25        
2    | NULL        
3    | 0.1111111111
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Zero has no reciprocal and gives infinity.

<!-- example: table/reference/dataframe/reciprocal_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({0.0, 0.5, -4.0}))},
  });
  out.writeln(data.reciprocal());
  return 0;
}
```

Output

```text
============
     | edge 
------------
0    |  inf 
1    |  2   
2    | -0.25
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/reciprocal_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().reciprocal());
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

- [`div`](div.md): division by a scalar or another shelf
