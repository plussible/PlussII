<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 53a7ae31299c -->

# DataFrame::rpow

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rpow(double other) const
```

## What It Does

The reflected (right-hand) form of [`pow()`](pow.md): computes `other ^ frame` (the
scalar raised to each feature's value as the exponent) instead of `frame ^ other`
(each feature's value raised to the scalar exponent). Exponentiation is emphatically
not commutative, so this is one of the reflected methods where the result looks
nothing like its forward counterpart.

- Non-numeric features are always left unchanged.
- Like [`pow()`](pow.md), `rpow()` always evaluates feature-by-feature rather than as a
  single batched matrix operation internally — an implementation detail with no
  observable effect on the result.
- Only accepts a scalar `double` — see [`radd()`](radd.md) for why there is no
  reflected `DataFrame` or `Shelf` overload.

## Parameters

**other** (`double`)

The scalar base; each numeric feature's value is used as the exponent.

## Returns

`DataFrame`
    A new frame, same shape as the source, holding `other` raised to the power of
    every numeric feature's value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare `rpow()` against plain `pow()` on the same data.

<!-- example: table/reference/dataframe/rpow_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto reflected = values.rpow(2.0);
  std::cout << reflected; std::cout << "\n";
  auto forward = values.pow(2.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 4   
b    | 8   
c    | 16  
-----------
[3 cs x 1 feat]
===========
     | x   
-----------
a    | 4   
b    | 9   
c    | 16  
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 ^ a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rpow_2.cpp -->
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
  std::cout << frame.rpow(10.0) << "\n";
  std::cout << frame.rpow(2.0) << "\n";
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
=========================
     | a           b     
-------------------------
0    | 10          100   
1    | 10000       1000  
2    | 1000000000  100000
-------------------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 2     4   
1    | 16    8   
2    | 512   32  
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rpow_3.cpp -->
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
    std::cout << bad.rpow(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rpow: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rpow: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::pow`](pow.md): the forward form.
- [`DataFrame::radd`](radd.md): the reflected addition, explaining the full reflected
  family's scalar-only shape.
- [`DataFrame::rmul`](rmul.md): the reflected multiplication, where (unlike here)
  operand order never changes the result.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="round.html">
    <span class="label">Previous</span>
    <span class="title">round</span>
  </a>
  <a class="next-link" href="rsub.html">
    <span class="label">Next</span>
    <span class="title">rsub</span>
  </a>
</div>

