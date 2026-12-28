<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 586a3760c1d6 -->

# Shelf::log10

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::log10() const
```

## What It Does

Applies the base-10 logarithm to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- `log10(0)` is `-Inf` and a negative value gives `NaN`. It never throws on a value outside the function's domain.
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

Base-10 logarithms of powers of ten.

<!-- example: table/reference/shelf/log10_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({1.0, 10.0, 1000.0, 0.01}));
  out.writeln(values.log10());
  return 0;
}
```

Output

```text
0  0
1  1
2  3
3  -2
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/log10_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 10, 100, 1000}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.log10());
  return 0;
}
```

Output

```text
0  0
1  NULL
2  2
3  3
ptype: Series
```
<!-- /example -->

### Example 3

`log10(0)` is `-Inf` and a negative value gives `NaN`; neither throws.

<!-- example: table/reference/shelf/log10_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({0.0, -1.0, 1e-300}));
  out.writeln(edge.log10());
  return 0;
}
```

Output

```text
0  -inf
1  NaN
2  -300
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/log10_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.log10());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::log10 is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::log`](log.md): the natural logarithm.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="log.html">
    <span class="label">Previous</span>
    <span class="title">log</span>
  </a>
  <a class="next-link" href="log1p.html">
    <span class="label">Next</span>
    <span class="title">log1p</span>
  </a>
</div>
