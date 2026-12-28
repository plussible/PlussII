<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 054b6eafd995 -->

# Shelf::log1p

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::log1p() const
```

## What It Does

Applies `ln(1 + x)`, accurate for a small `x` to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- `log1p(-1)` is `-Inf` and a value below -1 gives `NaN`. It never throws on a value outside the function's domain.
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

`log1p` at zero, at e - 1 and at 9.

<!-- example: table/reference/shelf/log1p_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 1.718281828459045, 9.0}));
  out.writeln(values.log1p());
  return 0;
}
```

Output

```text
0  0
1  1
2  2.302585093
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/log1p_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.log1p());
  return 0;
}
```

Output

```text
0  0
1  NULL
2  1.098612289
3  1.386294361
ptype: Series
```
<!-- /example -->

### Example 3

For a tiny `x` the result is close to `x` without the loss that `log(1 + x)` suffers; `log1p(-1)` is `-Inf` and `x` below -1 gives `NaN`.

<!-- example: table/reference/shelf/log1p_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1e-12, -1.0, -2.0}));
  out.writeln(edge.log1p());
  return 0;
}
```

Output

```text
0  1e-12
1  -inf
2  NaN
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/log1p_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.log1p());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::log1p is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::expm1`](expm1.md): its inverse.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log10.html">
    <span class="label">Previous</span>
    <span class="title">log10</span>
  </a>
  <a class="next-link" href="log2.html">
    <span class="label">Next</span>
    <span class="title">log2</span>
  </a>
</div>
