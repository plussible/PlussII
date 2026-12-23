<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 129fc895a1a1 -->

# DataFrame::rdiv

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rdiv(double other) const
```

## What It Does

The reflected (right-hand) form of [`div()`](div.md): computes `other / frame` instead
of `frame / other`. Unlike [`rmul()`](rmul.md), the reflected and forward forms
genuinely disagree here, since division is not commutative.

```{important} rdiv() and rtruediv() are the same operation
Just like [`div()`](div.md) and [`truediv()`](truediv.md) are verified-identical at the
forward level, `rdiv()` and [`rtruediv()`](rtruediv.md) are the same reflected
operation under two names — see `rtruediv()` for the side-by-side confirmation.
```

- `rdiv(other)` computes `other / frame`; [`div(other)`](div.md) computes
  `frame / other`. The two only coincide when `frame`'s values and `other` are equal.
- `rdiv()` and `rtruediv()` are verified to be the same operation, mirroring the
  forward `div()`/`truediv()` identity.
- Only accepts a scalar `double` — see [`radd()`](radd.md) for why there is no
  reflected `DataFrame` or `Shelf` overload.
- Dividing by a frame value of `0` produces the usual floating-point division-by-zero
  result (`inf` or `NaN`, depending on the numerator), not an exception.

## Parameters

**other** (`double`)

The scalar that the frame's values divide.

## Returns

`DataFrame`
    A new frame, same shape as the source, holding `other` divided by every numeric
    feature's value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare `rdiv()` against plain `div()` on the same data.

<!-- example: table/reference/dataframe/rdiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto reflected = values.rdiv(10.0);
  std::cout << reflected; std::cout << "\n";
  auto forward = values.div(10.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | x          
------------------
a    | 5          
b    | 3.333333333
c    | 2.5        
------------------
[3 cs x 1 feat]
===========
     | x   
-----------
a    | 0.2 
b    | 0.3 
c    | 0.4 
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 / a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rdiv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  std::cout << frame.rdiv(10.0) << "\n";
  std::cout << frame.rdiv(2.0) << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
===============================
     | a            b          
-------------------------------
0    | 10           5          
1    | 2.5          3.333333333
2    | 1.111111111  2          
-------------------------------
[3 cs x 2 feat]
=================================
     | a             b           
---------------------------------
0    | 2             1           
1    | 0.5           0.6666666667
2    | 0.2222222222  0.4         
---------------------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rdiv_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  DataFrame bad;
  try {
    std::cout << bad.rdiv(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rdiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rdiv: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::div`](div.md): the forward form.
- [`DataFrame::rtruediv`](rtruediv.md): the verified-identical alternate name for this
  same reflected operation.
- [`DataFrame::rfloordiv`](rfloordiv.md): the reflected floor-division, which rounds
  `other / frame` down to a whole number.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rank.html">
    <span class="label">Previous</span>
    <span class="title">rank</span>
  </a>
  <a class="next-link" href="rename.html">
    <span class="label">Next</span>
    <span class="title">rename</span>
  </a>
</div>

