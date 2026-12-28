<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ed6f9cd0e024 -->

# Shelf::expm1

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::expm1() const
```

## What It Does

Applies `e^x - 1`, accurate for a small `x` to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- Approaches -1 for a large negative value. It never throws on a value outside the function's domain.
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

`expm1` at zero, one and minus one.

<!-- example: table/reference/shelf/expm1_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({0.0, 1.0, -1.0}));
  out.writeln(values.expm1());
  return 0;
}
```

Output

```text
0  0
1  1.718281828
2  -0.6321205588
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/expm1_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{0, 1, 2, 3}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.expm1());
  return 0;
}
```

Output

```text
0  0
1  NULL
2  6.389056099
3  19.08553692
ptype: Series
```
<!-- /example -->

### Example 3

For a tiny `x` the result is close to `x` without the loss that `exp(x) - 1` suffers; for a large negative `x` it approaches -1.

<!-- example: table/reference/shelf/expm1_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({1e-12, -50.0, 5.0}));
  out.writeln(edge.expm1());
  return 0;
}
```

Output

```text
0  1e-12
1  -1
2  147.4131591
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/expm1_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.expm1());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::expm1 is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::log1p`](log1p.md): its inverse.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="exp.html">
    <span class="label">Previous</span>
    <span class="title">exp</span>
  </a>
  <a class="next-link" href="extract.html">
    <span class="label">Next</span>
    <span class="title">extract</span>
  </a>
</div>
