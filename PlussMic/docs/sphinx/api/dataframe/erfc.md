<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 84d653a6a120 -->

# DataFrame::erfc

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::erfc() const
```

## What It Does

Applies the complementary error function, `erfc(x) = 1 − erf(x)`, to every element. Use it for large `x`, where `1 − erf(x)` would lose its digits to rounding. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/erfc.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- The result runs from 2 down to 0 and is 1 at 0.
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

The complementary error function of a few values. A text column rides along unchanged.

<!-- example: table/reference/dataframe/erfc_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({-1.0, 0.0, 0.5, 2.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.erfc());
  return 0;
}
```

Output

```text
===========================
     | x               name
---------------------------
0    | 1.842700793     a   
1    | 1               b   
2    | 0.4795001222    c   
3    | 0.004677734981  d   
---------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/erfc_2.cpp -->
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
  out.writeln(data.erfc());
  return 0;
}
```

Output

```text
====================
     | n            
--------------------
0    | 1            
1    | 0.1572992071 
2    | NULL         
3    | 2.2090497e-05
--------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

For a large value the result keeps small digits that `1 - erf(x)` would round to zero.

<!-- example: table/reference/dataframe/erfc_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({-3.0, 0.0, 3.0, 10.0}))},
  });
  out.writeln(data.erfc());
  return 0;
}
```

Output

```text
======================
     | edge           
----------------------
0    | 1.99997791     
1    | 1              
2    | 2.2090497e-05  
3    | 2.088487584e-45
----------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/erfc_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().erfc());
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

- [`erf`](erf.md): the function this one complements
