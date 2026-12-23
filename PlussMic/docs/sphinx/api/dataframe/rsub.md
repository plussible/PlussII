<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 91b4cb330f2e -->

# DataFrame::rsub

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::rsub(double other) const
```

## What It Does

The reflected (right-hand) form of [`sub()`](sub.md): computes `other - frame` instead
of `frame - other`. Unlike [`radd()`](radd.md), the reflected and forward forms
genuinely disagree here, since subtraction is not commutative.

- `rsub(other)` computes `other - frame`; [`sub(other)`](sub.md) computes
  `frame - other`. The two are only equal when the frame's values are `0`.
- Like all reflected methods, `rsub()` only accepts a scalar `double` — see
  [`radd()`](radd.md) for why there is no reflected `DataFrame` or `Shelf` overload.

## Parameters

**other** (`double`)

The scalar that the frame's values are subtracted from.

## Returns

`DataFrame`
    A new frame, same shape as the source, holding `other` minus every numeric
    feature's value. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compare `rsub()` against plain `sub()` on the same data.

<!-- example: table/reference/dataframe/rsub_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = DataFrame({
      {"x", pluss::make_series({2.0, 3.0, 4.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto reflected = values.rsub(10.0);
  std::cout << reflected; std::cout << "\n";
  auto forward = values.sub(10.0);
  std::cout << forward; std::cout << "\n";
  return 0;
}
```

Output

```text
===========
     | x   
-----------
a    | 8   
b    | 7   
c    | 6   
-----------
[3 cs x 1 feat]
===========
     | x   
-----------
a    | -8  
b    | -7  
c    | -6  
-----------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

The scalar goes on the left, so each value `a` becomes `10.0 - a`; a second scalar shows the same rule.

<!-- example: table/reference/dataframe/rsub_2.cpp -->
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
  std::cout << frame.rsub(10.0) << "\n";
  std::cout << frame.rsub(2.0) << "\n";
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
0    | 9     8   
1    | 6     7   
2    | 1     5   
-----------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    |  1     0  
1    | -2    -1  
2    | -7    -3  
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/rsub_3.cpp -->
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
    std::cout << bad.rsub(10.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rsub: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rsub: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::sub`](sub.md): the forward form.
- [`DataFrame::radd`](radd.md): the reflected addition, where operand order does not
  change the result.
- [`DataFrame::rtruediv`](rtruediv.md): the reflected division, another
  non-commutative case worth double-checking operand order for.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rpow.html">
    <span class="label">Previous</span>
    <span class="title">rpow</span>
  </a>
  <a class="next-link" href="rtruediv.html">
    <span class="label">Next</span>
    <span class="title">rtruediv</span>
  </a>
</div>

