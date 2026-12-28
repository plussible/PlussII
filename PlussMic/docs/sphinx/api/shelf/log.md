<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4c8e099a6f37 -->

# Shelf::log

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::log() const
```

## What It Does

Applies the elementwise natural logarithm (`ln`). Requires the shelf to be
`Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64`
before the logarithm is computed — `log()` never throws on integer input purely for
being integer.

Standard IEEE-754 domain behavior applies: `log(0.0)` produces `-Inf`, and
`log(negative)` produces `NaN`, rather than throwing.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- `log(0.0)` yields `-Inf`; `log(negative)` yields `NaN` — neither throws. Check
  with [`isfinite()`](isfinite.md) / [`isnan()`](isnan.md) afterward if that matters.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, holding the natural log of
    each element (promoted to a floating scalar type if the input was integral).

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Natural log of positive values.

<!-- example: table/reference/shelf/log_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({1.0, 10.0, 100.0}));
  auto out = values.log();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  2.302585093
2  4.605170186
ptype: Series
```
<!-- /example -->

### Example 2

`log(0.0)` and `log(negative)` don't throw — they produce `-Inf` and `NaN`, following standard IEEE-754 domain conventions.

<!-- example: table/reference/shelf/log_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_cases = Shelf(pluss::make_series({0.0, -5.0}));
  auto out2 = edge_cases.log();
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  -inf
1  NaN
ptype: Series
```
<!-- /example -->

### Example 3

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/log_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.log();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::log is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/log_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.log();
    std::cout << "log: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::log is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/log_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto edge_cases = Shelf(pluss::make_series({0.0, -5.0}));
  Shelf bad;
  try {
    auto out2 = bad.log();
  } catch (const pluss::Error& e) {
    std::cout << "log: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
log: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::exp`](exp.md): the inverse transform.
- [`Shelf::pow`](pow.md): general exponentiation, for bases other than *e*.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="length.html">
    <span class="label">Previous</span>
    <span class="title">length</span>
  </a>
  <a class="next-link" href="log10.html">
    <span class="label">Next</span>
    <span class="title">log10</span>
  </a>
</div>

