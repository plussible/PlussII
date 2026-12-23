<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: eaac62c03ffa -->

# DataFrame::rfloordiv

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rfloordiv(double other) const
```

## What It Does

The reflected (right-hand) form of [`floordiv()`](floordiv.md): computes
`floor(other / frame)` instead of `floor(frame / other)`. Like the forward pair, this
is the one reflected arithmetic method whose result genuinely differs from
[`rdiv()`](rdiv.md)/[`rtruediv()`](rtruediv.md) in value, not just in name — it always
rounds the quotient down after dividing.

- Non-numeric features are always left unchanged.
- `rfloordiv()` always rounds the quotient down to the nearest whole number, exactly
  like the forward [`floordiv()`](floordiv.md), just with the operand order reversed.
- Only accepts a scalar `double` — see [`radd()`](radd.md) for why there is no
  reflected `DataFrame` or `Shelf` overload.

## Parameters

**other** (`double`)

The scalar that the frame's values floor-divide.

## Returns

`DataFrame`
    A new frame, same shape as the source, holding `other` floor-divided by every
    numeric feature's value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Floor-divide a scalar by every numeric feature.

<!-- example: table/reference/dataframe/rfloordiv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = values.rfloordiv(10.0);
  std::cout << out; std::cout << "\n";
  auto forward = values.floordiv(10.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 5   
b    | 3   
c    | 2   
-----------
[3 cs x 1 feat]
===========
     | x   
-----------
a    | 0   
b    | 0   
c    | 0   
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `floor(10.0 / a)`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rfloordiv_2.cpp -->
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
  std::cout << frame.rfloordiv(10.0) << "\n";
  std::cout << frame.rfloordiv(2.0) << "\n";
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
0    | 10    5   
1    | 2     3   
2    | 1     2   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 2     1   
1    | 0     0   
2    | 0     0   
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rfloordiv_3.cpp -->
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
    std::cout << bad.rfloordiv(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rfloordiv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rfloordiv: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::floordiv`](floordiv.md): the forward form.
- [`DataFrame::rdiv`](rdiv.md) / [`DataFrame::rtruediv`](rtruediv.md): the reflected
  ordinary division, without flooring.
- [`DataFrame::rmod`](rmod.md): the reflected remainder left over after this
  floor-division.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="reshuffle.html">
    <span class="label">Previous</span>
    <span class="title">reshuffle</span>
  </a>
  <a class="next-link" href="rmod.html">
    <span class="label">Next</span>
    <span class="title">rmod</span>
  </a>
</div>

