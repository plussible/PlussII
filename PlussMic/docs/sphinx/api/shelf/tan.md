<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1249fc232d28 -->

# Shelf::tan

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::tan() const
```

## What It Does

Applies the tangent of an angle in radians to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- The result is unbounded near odd multiples of π/2. It never throws on a value outside the function's domain.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, holding the result for each element (promoted to a floating scalar type if the input was integral). The validity mask carries through unchanged.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

Checklist: floating values (Example 1), integers with a `NULL` cell (Example 2), the edge of the domain (Example 3), a text shelf that is refused (Example 4).

### Example 1

Tangents of 0, π/4 and -π/4 radians.

<!-- example: table/reference/shelf/tan_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 0.7853981634, -0.7853981634}));
  out.writeln(values.tan());
  return 0;
}
```

Output

```text
0  0
1  1
2  -1
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/tan_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.tan());
  return 0;
}
```

Output

```text
0  0
1  NULL
2  -2.185039863
3  -0.1425465431
ptype: Series
```
<!-- /example -->

### Example 3

Near an odd multiple of π/2 the tangent is huge but finite, because no double equals π/2 exactly.

<!-- example: table/reference/shelf/tan_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1.5707963268, 1.5707963267948966, 3.1415926536}));
  out.writeln(edge.tan());
  return 0;
}
```

Output

```text
0  -1.9594734e+11
1  1.633123935e+16
2  1.020682393e-11
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/tan_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.tan());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::tan is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::atan`](atan.md): the inverse.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="take.html">
    <span class="label">Previous</span>
    <span class="title">take</span>
  </a>
  <a class="next-link" href="tanh.html">
    <span class="label">Next</span>
    <span class="title">tanh</span>
  </a>
</div>
