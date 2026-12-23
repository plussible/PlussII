<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e90840dde82e -->

# DataFrame::abs

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::abs() const
```

## What It Does

Replaces every numeric feature with its absolute value, cell by cell. A negative value
becomes its positive counterpart, a positive value is left as-is, and a null cell stays
null — `abs()` only ever changes the sign of an observed number, never invents a value
for a missing one.

- `abs()` applies to **every** numeric feature on the frame at once; there is no
  per-feature selector. Apply it to one feature at a time via
  [`assign()`](assign.md) if only some columns should change.
- Non-numeric features pass through completely unchanged.
- Nulls pass through completely unchanged — `abs()` is not a substitute for
  [`fillnull()`](fillnull.md).

## Parameters

`None`

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature replaced by its
    absolute value. Non-numeric features (`Note`, `Timeline`, `TimeIndex`) are left
    exactly as they were.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Take the absolute value of a signed numeric feature.

<!-- example: table/reference/dataframe/abs_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto readings = DataFrame({
      {"delta", Shelf(pluss::make_series({-5.0, 3.0, 0.0, -2.5}), pluss::make_series(std::vector<bool>{true, true, false, true}))},
      {"city",  pluss::make_note({"Accra", "Tema", "Kumasi", "Ho"})},
  });

  std::cout << readings; std::cout << "\n";
  auto magnitudes = readings.abs();
  std::cout << magnitudes; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | delta  city  
--------------------
0    | -5     Accra 
1    |  3     Tema  
2    | NULL   Kumasi
3    | -2.5   Ho    
--------------------
[4 cs x 2 feat]
====================
     | delta  city  
--------------------
0    | 5      Accra 
1    | 3      Tema  
2    | NULL   Kumasi
3    | 2.5    Ho    
--------------------
[4 cs x 2 feat]
```
<!-- /example -->

### Example 2

Every value in every feature changes sign when it is negative.

<!-- example: table/reference/dataframe/abs_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.abs() << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | -1.5   0  
1    |  2    -4  
2    | -3     6  
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 1.5   0   
1    | 2     4   
2    | 3     6   
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/abs_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({-1.5, 2.0, -3.0}))},
      {"b", Shelf(pluss::make_series({0.0, -4.0, 6.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.abs() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "abs: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
abs: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::round`](round.md): a different elementwise numeric cleanup, rounding
  instead of taking a magnitude.
- [`DataFrame::clip`](clip.md): bound values into a range instead of flipping their sign.
- [`DataFrame::replace`](replace.md): swap specific values rather than transforming every
  cell the same way.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="add.html">
    <span class="label">Next</span>
    <span class="title">add</span>
  </a>
</div>

