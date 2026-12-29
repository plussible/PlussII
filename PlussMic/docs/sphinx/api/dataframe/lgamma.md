<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e4cf294ef0a6 -->

# DataFrame::lgamma

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::lgamma() const
```

## What It Does

Applies the natural logarithm of the absolute value of the gamma function, `ln|Γ(x)|`, to every element. For a whole number `n` it is `ln((n − 1)!)`, which stays finite for large `n`. It leaves the frame you call it on alone and returns a new one; there is no in-place form. It is the same function as the [`Shelf`](../shelf/lgamma.md) method, applied to every number.

- Every numeric feature is worked on, cell by cell; a whole-number numeric feature is read as `Float64`.
- Zero and the negative whole numbers give `Inf`, where the gamma function has poles.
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

The log-gamma of a few values; `lgamma(5)` is `ln(24)`. A text column rides along unchanged.

<!-- example: table/reference/dataframe/lgamma_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"x", Shelf(pluss::make_series({0.5, 1.0, 2.0, 5.0}))},
      {"name", Shelf(pluss::make_note({"a", "b", "c", "d"}))},
  });
  out.writeln(data.lgamma());
  return 0;
}
```

Output

```text
=========================
     | x             name
-------------------------
0    | 0.5723649429  a   
1    | 0             b   
2    | 0             c   
3    | 3.17805383    d   
-------------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Whole numbers are read as `Float64`, and the missing value stays missing.

<!-- example: table/reference/dataframe/lgamma_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"n", Shelf(pluss::make_series(std::vector<std::int64_t>{1, 3, 10, 11}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
  });
  out.writeln(data.lgamma());
  return 0;
}
```

Output

```text
===================
     | n           
-------------------
0    | 0           
1    | 0.6931471806
2    | NULL        
3    | 15.10441257 
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 3

The poles of the gamma function give infinity, and a large argument stays finite.

<!-- example: table/reference/dataframe/lgamma_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  const auto data = DataFrame({
      {"edge", Shelf(pluss::make_series({0.0, -1.0, 0.5, 100.0}))},
  });
  out.writeln(data.lgamma());
  return 0;
}
```

Output

```text
===================
     | edge        
-------------------
0    | inf         
1    | inf         
2    | 0.5723649429
3    | 359.1342054 
-------------------
[4 cs x 1 feat]
```
<!-- /example -->

### Example 4

An error: a frame declared without a value cannot be worked on.

<!-- example: table/reference/dataframe/lgamma_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  try {
    out.writeln(DataFrame().lgamma());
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

- [`log`](log.md): the natural logarithm
