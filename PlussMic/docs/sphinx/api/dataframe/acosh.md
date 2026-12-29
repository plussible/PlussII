<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fbe64ceb5a0e -->

# DataFrame::acosh

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::acosh() const
```

## What It Does

Applies the inverse hyperbolic cosine, `acosh(x) = ln(x + √(x² − 1))`, to every element. It is defined for `x ≥ 1`. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/acosh.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- A value below 1 gives `NaN`; exactly 1 gives 0. It never throws on a value outside the function's domain.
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

Inverse hyperbolic cosines of values from 1 upwards. A text column rides along unchanged.

<!-- example: table/reference/dataframe/acosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 10.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c"}))},
  });
  out.writeln(data.acosh());
  return 0;
}
```

Output

```text
========================
     | x            name
------------------------
0    | 0            a   
1    | 1.316957897  b   
2    | 2.993222846  c   
------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/acosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 5, 9, 10}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.acosh());
  return 0;
}
```

Output

```text
==================
     | n          
------------------
0    | 0          
1    | 2.29243167 
2    | NULL       
3    | 2.993222846
------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

A value below 1 has no real result and becomes `NaN`; 1 gives 0.

<!-- example: table/reference/dataframe/acosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({0.5, 1.0, 10.0}))},
  });
  out.writeln(data.acosh());
  return 0;
}
```

Output

```text
==================
     | edge       
------------------
0    | NaN        
1    | 0          
2    | 2.993222846
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/acosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().acosh());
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

- [`cosh`](cosh.md): the function this one inverts
