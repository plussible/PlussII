<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 608ced59e3f2 -->

# Shelf::sin

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::sin() const
```

## What It Does

Applies the sine of an angle in radians to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- The result is always between -1 and 1. It never throws on a value outside the function's domain.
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

Sines of 0, π/6 and π/2 radians, the angles given to ten digits.

<!-- example: table/reference/shelf/sin_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 0.5235987756, 1.5707963268}));
  out.writeln(values.sin());
  return 0;
}
```

Output

```text
0  0
1  0.5
2  1
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/sin_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.sin());
  return 0;
}
```

Output

```text
0  0
1  NULL
2  0.9092974268
3  0.1411200081
ptype: Series
```
<!-- /example -->

### Example 3

The sine is periodic, so a large angle still lands between -1 and 1; π rounded to ten digits gives a result near zero, not an exact zero.

<!-- example: table/reference/shelf/sin_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({3.1415926536, -1.5707963268, 100.0}));
  out.writeln(edge.sin());
  return 0;
}
```

Output

```text
0  -1.020682393e-11
1  -1
2  -0.5063656411
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/sin_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.sin());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::sin is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::cos`](cos.md): the cosine.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sign.html">
    <span class="label">Previous</span>
    <span class="title">sign</span>
  </a>
  <a class="next-link" href="sinh.html">
    <span class="label">Next</span>
    <span class="title">sinh</span>
  </a>
</div>
