<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 666c7e67f191 -->

# Shelf::sign

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::sign() const
```

## What It Does

Applies -1, 0 or 1 by the sign of the value to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- A `NaN` stays `NaN`. It never throws on a value outside the function's domain.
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

The sign of negative, zero and positive values; a tiny positive value is still 1.

<!-- example: table/reference/shelf/sign_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-3.5, 0.0, 2.0, 1e-300}));
  out.writeln(values.sign());
  return 0;
}
```

Output

```text
0  -1
1  0
2  1
3  1
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/sign_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{-5, 0, 7, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.sign());
  return 0;
}
```

Output

```text
0  -1
1  NULL
2  1
3  1
ptype: Series
```
<!-- /example -->

### Example 3

A `NaN` stays `NaN` (it has no sign), and negative zero gives zero.

<!-- example: table/reference/shelf/sign_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

#include <limits>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({std::numeric_limits<double>::quiet_NaN(), -0.0, 1e300}));
  out.writeln(edge.sign());
  return 0;
}
```

Output

```text
0  NaN
1  0
2  1
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/sign_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.sign());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::sign is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::abs`](abs.md): the magnitude.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shuffle.html">
    <span class="label">Previous</span>
    <span class="title">shuffle</span>
  </a>
  <a class="next-link" href="sin.html">
    <span class="label">Next</span>
    <span class="title">sin</span>
  </a>
</div>
