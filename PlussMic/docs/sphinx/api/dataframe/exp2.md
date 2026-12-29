<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c2966cd5a7e5 -->

# DataFrame::exp2

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::exp2() const
```

## What It Does

Returns `2` raised to every element, `2^x`. The exponent may be a fraction or negative. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/exp2.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- A result too large for `Float64` is `Inf`, and a very negative exponent gives 0.
- A whole-number column is read as exponents, so `3` gives 8.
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

Powers of two for whole and fractional exponents. A text column rides along unchanged.

<!-- example: table/reference/dataframe/exp2_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-1.0, 0.0, 0.5, 10.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.exp2());
  return 0;
}
```

Output

```text
========================
     | x            name
------------------------
0    | 0.5          a   
1    | 1            b   
2    | 1.414213562  c   
3    | 1024         d   
------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/exp2_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{3, 10, 20, 21}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.exp2());
  return 0;
}
```

Output

```text
==============
     | n      
--------------
0    | 8      
1    | 1024   
2    | NULL   
3    | 2097152
--------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A very large exponent overflows to infinity and a very negative one underflows to zero.

<!-- example: table/reference/dataframe/exp2_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-1075.0, -1.0, 1024.0}))},
  });
  out.writeln(data.exp2());
  return 0;
}
```

Output

```text
===========
     | edge
-----------
0    | 0   
1    | 0.5 
2    | inf 
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/exp2_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().exp2());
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

- [`exp`](exp.md): e raised to every element
