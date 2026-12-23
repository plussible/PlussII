<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bba97d5831cd -->

# Shelf::exp

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::exp() const
```

## What It Does

Applies the elementwise natural exponential (`e^x`) — the inverse of
[`log()`](log.md). Requires the shelf to be `Series`-kind. A non-floating scalar
type (integer, bool) is promoted to `Float64` before the exponential is computed.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- A `NULL` cell on input stays `NULL` on output.

## Parameters

`None`

## Returns

`Shelf`
    A new `Series`-kind shelf, same length as `*this`, holding `exp(x)` for each
    element (promoted to a floating scalar type if the input was integral).

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Exponentiate a small numeric shelf.

<!-- example: table/reference/shelf/exp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({0.0, 1.0, 2.0}));
  auto out = values.exp();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  2.718281828
2  7.389056099
ptype: Series
```
<!-- /example -->

### Example 2

`log()` and `exp()` round-trip back to the original values (subject to ordinary floating-point precision).

<!-- example: table/reference/shelf/exp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto original = Shelf(pluss::make_series({5.0, 12.5, 100.0}));
  auto round_trip = original.log().exp();
  std::cout << round_trip; std::cout << "\n";
  return 0;
}
```

Output

```text
0  5
1  12.5
2  100
ptype: Series
```
<!-- /example -->

### Example 3

A non-`Series` shelf throws.

<!-- example: table/reference/shelf/exp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = notes.exp();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::exp is only valid for Series payload
```
<!-- /example -->

### Example 4

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/exp_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.exp();
    std::cout << "exp: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::exp is only valid for Series payload
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/exp_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({0.0, 1.0, 2.0}));
  Shelf bad;
  try {
    auto out = bad.exp();
  } catch (const pluss::Error& e) {
    std::cout << "exp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
exp: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::log`](log.md): the inverse transform.
- [`Shelf::pow`](pow.md): general exponentiation, for bases other than *e*.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="eq.html">
    <span class="label">Previous</span>
    <span class="title">eq</span>
  </a>
  <a class="next-link" href="extract.html">
    <span class="label">Next</span>
    <span class="title">extract</span>
  </a>
</div>

