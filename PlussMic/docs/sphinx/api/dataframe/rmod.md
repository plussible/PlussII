<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f18031bde7e5 -->

# DataFrame::rmod

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rmod(double other) const
```

## What It Does

The reflected (right-hand) form of [`mod()`](mod.md): computes `other mod frame`
instead of `frame mod other`. Like the rest of the non-commutative reflected family,
this genuinely differs from the forward form's result, not just its name.

- Non-numeric features are always left unchanged.
- `rmod(other)` computes `other mod frame`; [`mod(other)`](mod.md) computes
  `frame mod other`. These only coincide in special cases (for example, when
  `frame`'s values evenly divide `other` and vice versa).
- Only accepts a scalar `double` — see [`radd()`](radd.md) for why there is no
  reflected `DataFrame` or `Shelf` overload.

## Parameters

**other** (`double`)

The scalar dividend; each numeric feature's value is used as the divisor.

## Returns

`DataFrame`
    A new frame, same shape as the source, holding the remainder of `other` divided by
    every numeric feature's value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare `rmod()` against plain `mod()` on the same data.

<!-- example: table/reference/dataframe/rmod_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto reflected = values.rmod(10.0);
  std::cout << reflected; std::cout << "\n";
  auto forward = values.mod(10.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 0   
b    | 1   
c    | 2   
-----------
[3 cs x 1 feat]
===========
     | x   
-----------
a    | 2   
b    | 3   
c    | 4   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 mod a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rmod_2.cpp -->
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
  std::cout << frame.rmod(10.0) << "\n";
  std::cout << frame.rmod(2.0) << "\n";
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
0    | 0     0   
1    | 2     1   
2    | 1     0   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 0     0   
1    | 2     2   
2    | 2     2   
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rmod_3.cpp -->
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
    std::cout << bad.rmod(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rmod: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rmod: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::mod`](mod.md): the forward form.
- [`DataFrame::rfloordiv`](rfloordiv.md): the matching reflected floor-division
  quotient.
- [`DataFrame::rdiv`](rdiv.md) / [`DataFrame::rtruediv`](rtruediv.md): the reflected
  ordinary division, without a remainder.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rfloordiv.html">
    <span class="label">Previous</span>
    <span class="title">rfloordiv</span>
  </a>
  <a class="next-link" href="rmul.html">
    <span class="label">Next</span>
    <span class="title">rmul</span>
  </a>
</div>

