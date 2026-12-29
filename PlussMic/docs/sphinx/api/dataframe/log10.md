<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 66674dbfa04e -->

# DataFrame::log10

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::log10() const
```

## What It Does

Applies the base-10 logarithm to every element. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/log10.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Zero gives `-Inf` and a negative value gives `NaN`; it never throws.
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

Base-10 logarithms of powers of ten. A text column rides along unchanged.

<!-- example: table/reference/dataframe/log10_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 10.0, 100.0, 0.001}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.log10());
  return 0;
}
```

Output

```text
=================
     | x     name
-----------------
0    |  0    a   
1    |  1    b   
2    |  2    c   
3    | -3    d   
-----------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/log10_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 100, 10000, 10001}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.log10());
  return 0;
}
```

Output

```text
==================
     | n          
------------------
0    | 0          
1    | 2          
2    | NULL       
3    | 4.000043427
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

Zero gives negative infinity and a negative value gives `NaN`.

<!-- example: table/reference/dataframe/log10_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({0.0, 1.0, -1.0}))},
  });
  out.writeln(data.log10());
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
2    |  NaN
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/log10_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().log10());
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

- [`log2`](log2.md): the base-2 logarithm
