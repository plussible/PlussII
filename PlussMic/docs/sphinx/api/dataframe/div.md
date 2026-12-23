<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c1bdc398a369 -->

# DataFrame::div

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::div(double other) const
DataFrame DataFrame::div(const DataFrame& other) const
DataFrame DataFrame::div(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::div(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::div(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::div(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise division. `div()` shares the exact same overload
shape and alignment rules as [`add()`](add.md) and the rest of the arithmetic family —
see `add()`'s "What It Does" for the full explanation of the scalar/frame/Shelf
operand shapes and the `axis`/`options` parameters.

```{important} div() and truediv() are the same operation
`div()` and [`truediv()`](truediv.md) both perform ordinary floating-point division —
verified against the underlying numeric kernel, they compute identical results for
every input, including integer-typed features. Neither one truncates or floors the
result the way [`floordiv()`](floordiv.md) does. Both names are provided so code
reading like `df.div(2)` and code reading like `df.truediv(2)` (for readers coming
from a background where "true division" is a meaningful distinction from floor
division) are both available — pick whichever reads better at the call site, since
there is no behavioral reason to prefer one over the other.
```

- Non-numeric features are always left unchanged.
- `div()` and `truediv()` are verified to be identical operations — see the note
  above.
- For integer-style division that rounds down to the nearest whole number instead, use
  [`floordiv()`](floordiv.md).
- Shares its full overload shape, alignment semantics, and `AlignOptions` behavior with
  [`add()`](add.md), [`sub()`](sub.md), [`mul()`](mul.md), [`floordiv()`](floordiv.md),
  [`mod()`](mod.md), and [`pow()`](pow.md).

## Parameters

**other**

The right-hand operand, dividing the current frame: `double` (broadcast scalar),
`const DataFrame&` (aligned frame-to-frame), or `const Shelf&` (broadcast per
`axis`).

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`add()`](add.md)'s `axis`: `Axis::Feature` (default) supplies one
value per feature; `Axis::Case` supplies one value per case.

**options** (`AlignOptions`, optional)

Same meaning as [`add()`](add.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, with every numeric feature divided by
    `other`. Non-numeric features are left unchanged.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Divide every numeric feature by a scalar.

<!-- example: table/reference/dataframe/div_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = counts.div(2.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | total
------------
a    | 3.5  
b    | 4.5  
c    | 5    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

`truediv()` on the same data produces the identical result.

<!-- example: table/reference/dataframe/div_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto out_truediv = counts.truediv(2.0);
  std::cout << out_truediv; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | total
------------
a    | 3.5  
b    | 4.5  
c    | 5    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Divide one frame by another elementwise, using the default positional alignment.

<!-- example: table/reference/dataframe/div_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = DataFrame({
      {"amount", Shelf(pluss::make_series({100.0, 200.0, 50.0}))},
  }, Shelf(pluss::make_note({"a", "b", "c"})));

  auto right = DataFrame({
      {"amount", Shelf(pluss::make_series({4.0, 5.0, 2.0}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));

  auto out = left.div(right);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | amount
-------------
a    | 25    
b    | 40    
c    | 25    
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 4

The `Shelf` overload with `axis` passed explicitly as `Axis::Feature` — one divisor per feature, broadcast down every case in that column.

<!-- example: table/reference/dataframe/div_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = DataFrame({
      {"x", Shelf(pluss::make_series({100.0, 200.0}))},
      {"y", Shelf(pluss::make_series({50.0, 25.0}))},
  }, Shelf(pluss::make_note({"p", "q"})));

  auto divisors = Shelf(pluss::make_series({4.0, 5.0}));
  auto out_shelf = values.div(divisors, Axis::Feature);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | x     y   
-----------------
p    | 25    10  
q    | 50    5   
-----------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/div_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.div(other);
    std::cout << "div: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::div(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/div_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));
  DataFrame bad;
  try {
    auto out = bad.div(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "div: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
div: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the full explanation of the shared operand shapes and
  `axis`/`options` parameters this family uses.
- [`DataFrame::truediv`](truediv.md): the verified-identical alternate name for this
  same operation.
- [`DataFrame::floordiv`](floordiv.md): the distinct floor-division operation.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="describe.html">
    <span class="label">Previous</span>
    <span class="title">describe</span>
  </a>
  <a class="next-link" href="drop.html">
    <span class="label">Next</span>
    <span class="title">drop</span>
  </a>
</div>

