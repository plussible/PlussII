<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d7962b6b84e8 -->

# DataFrame::sigmoid

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::sigmoid() const
```

## What It Does

Applies the logistic function, `1 / (1 + e^(−x))`, to every element. It maps every real number into the interval 0 to 1 and is 0.5 at 0. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/sigmoid.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Large positive values approach 1 and large negative values approach 0 without overflowing.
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

The logistic function of a few values. A text column rides along unchanged.

<!-- example: table/reference/dataframe/sigmoid_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-2.0, 0.0, 2.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c"}))},
  });
  out.writeln(data.sigmoid());
  return 0;
}
```

Output

```text
========================
     | x            name
------------------------
0    | 0.119202922  a   
1    | 0.5          b   
2    | 0.880797078  c   
------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/sigmoid_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{0, 3, 6, 7}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.sigmoid());
  return 0;
}
```

Output

```text
===================
     | n           
-------------------
0    | 0.5         
1    | 0.9525741268
2    | NULL        
3    | 0.9990889488
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Far from zero the result saturates at the ends of its range.

<!-- example: table/reference/dataframe/sigmoid_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-20.0, 0.0, 20.0}))},
  });
  out.writeln(data.sigmoid());
  return 0;
}
```

Output

```text
======================
     | edge           
----------------------
0    | 2.061153618e-09
1    | 0.5            
2    | 0.9999999979   
----------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/sigmoid_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().sigmoid());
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

- [`logit`](logit.md): the inverse of this function
