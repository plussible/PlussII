<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 7e573086972e -->

# DataFrame::truediv

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::truediv(double other) const
DataFrame DataFrame::truediv(const DataFrame& other) const
DataFrame DataFrame::truediv(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::truediv(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::truediv(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::truediv(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The named-method form of elementwise division — and, verified against the underlying
numeric kernel, **the same operation as [`div()`](div.md)**. `truediv()` shares the
exact same overload shape and alignment rules as [`add()`](add.md) and the rest of the
arithmetic family — see `add()`'s "What It Does" for the full explanation of the
scalar/frame/Shelf operand shapes and the `axis`/`options` parameters.

```{important} truediv() and div() are the same operation
Both names route to the identical division kernel and produce identical results for
every input, including integer-typed features — neither one truncates or floors the
way [`floordiv()`](floordiv.md) does. `truediv()` exists as the more explicit name for
readers who want it clear this is ordinary (non-floor) division; `div()` is the
shorter alternative. There is no behavioral difference — pick whichever name reads
better at the call site.
```

- Non-numeric features are always left unchanged.
- `truediv()` and `div()` are verified to be identical operations — see the note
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

<!-- example: table/reference/dataframe/truediv_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));

  auto out = counts.truediv(2.0);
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

`div()` on the same data produces the identical result.

<!-- example: table/reference/dataframe/truediv_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto counts = DataFrame({
      {"total", pluss::make_series({7.0, 9.0, 10.0})},
  }, pluss::make_note({"a", "b", "c"}));
  auto out_div = counts.div(2.0);
  std::cout << out_div; std::cout << "\n";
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

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/truediv_3.cpp -->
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
    auto r = df.truediv(other);
    std::cout << "truediv: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::truediv(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/truediv_4.cpp -->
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
    auto out = bad.truediv(2.0);
  } catch (const pluss::Error& e) {
    std::cout << "truediv: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
truediv: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::add`](add.md): the full explanation of the shared operand shapes and
  `axis`/`options` parameters this family uses.
- [`DataFrame::div`](div.md): the verified-identical alternate name for this same
  operation.
- [`DataFrame::floordiv`](floordiv.md): the distinct floor-division operation.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transpose.html">
    <span class="label">Previous</span>
    <span class="title">transpose</span>
  </a>
  <a class="next-link" href="ts.html">
    <span class="label">Next</span>
    <span class="title">ts</span>
  </a>
</div>

