<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c3206775926c -->

# DataFrame::rtruediv

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rtruediv(double other) const
```

## What It Does

The reflected (right-hand) form of [`truediv()`](truediv.md): computes `other / frame`
instead of `frame / other` — and, verified against the underlying numeric kernel,
**the same operation as [`rdiv()`](rdiv.md)**. Like the forward pair
`div()`/`truediv()`, the two reflected names route to the identical division kernel.

- Non-numeric features are always left unchanged.
- `rtruediv()` and `rdiv()` are verified to be identical operations.
- Only accepts a scalar `double` — see [`radd()`](radd.md) for why there is no
  reflected `DataFrame` or `Shelf` overload.
- For the reflected floor-division variant that rounds `other / frame` down to a whole
  number instead, use [`rfloordiv()`](rfloordiv.md).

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

`rtruediv()` and `rdiv()` produce the identical result.

<!-- example: table/reference/dataframe/rtruediv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.rtruediv(10.0);
  std::cout << out; std::cout << "\n";
  auto out_rdiv = values.rdiv(10.0);
  std::cout << out_rdiv; std::cout << "\n";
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
==================
     | x          
------------------
a    | 5          
b    | 3.333333333
c    | 2.5        
------------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 / a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rtruediv_2.cpp -->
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
  std::cout << frame.rtruediv(10.0) << "\n";
  std::cout << frame.rtruediv(2.0) << "\n";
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

<!-- example: table/reference/dataframe/rtruediv_3.cpp -->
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
    std::cout << bad.rtruediv(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rtruediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rtruediv: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::truediv`](truediv.md): the forward form.
- [`DataFrame::rdiv`](rdiv.md): the verified-identical alternate name for this same
  reflected operation.
- [`DataFrame::rfloordiv`](rfloordiv.md): the distinct reflected floor-division.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rsub.html">
    <span class="label">Previous</span>
    <span class="title">rsub</span>
  </a>
  <a class="next-link" href="rxor.html">
    <span class="label">Next</span>
    <span class="title">rxor</span>
  </a>
</div>

