<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 573dd1508932 -->

# DataFrame::rmul

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rmul(double other) const
```

## What It Does

The reflected (right-hand) form of [`mul()`](mul.md): computes `other * frame` instead
of `frame * other`. Like [`radd()`](radd.md), this exists mainly for symmetry with the
rest of the reflected family — multiplication is commutative, so `rmul()` and `mul()`
always agree on the same operand.

- Only accepts a scalar `double`; there is no reflected `DataFrame` or `Shelf`
  overload — see [`radd()`](radd.md) for why.
- Multiplication is commutative, so `rmul()` never differs from `mul()` in result,
  unlike [`rdiv()`](rdiv.md), [`rsub()`](rsub.md), and the rest of the non-commutative
  reflected forms.

## Parameters

**other** (`double`)

The scalar multiplied against every numeric feature on the frame.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature multiplied by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`rmul()` and `mul()` produce the same result.

<!-- example: table/reference/dataframe/rmul_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.rmul(10.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 20  
b    | 30  
c    | 40  
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 * a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rmul_2.cpp -->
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
  std::cout << frame.rmul(10.0) << "\n";
  std::cout << frame.rmul(2.0) << "\n";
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
=================
     | a     b   
-----------------
0    | 10    20  
1    | 40    30  
2    | 90    50  
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 2     4   
1    | 8     6   
2    | 18    10  
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rmul_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.rmul(10.0);
  } catch (const pluss::Error& e) {
    std::cout << "rmul: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rmul: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::mul`](mul.md): the forward form.
- [`DataFrame::radd`](radd.md): the reflected addition, explaining the full reflected
  family's scalar-only shape.
- [`DataFrame::rdiv`](rdiv.md): the reflected division, where operand order genuinely
  changes the result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rmod.html">
    <span class="label">Previous</span>
    <span class="title">rmod</span>
  </a>
  <a class="next-link" href="ror.html">
    <span class="label">Next</span>
    <span class="title">ror</span>
  </a>
</div>

