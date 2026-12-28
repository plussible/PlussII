<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 76d0cd631040 -->

# Shelf::cosh

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::cosh() const
```

## What It Does

Applies the hyperbolic cosine to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- Even, and never below 1. It never throws on a value outside the function's domain.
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

Hyperbolic cosines either side of zero; the function is even.

<!-- example: table/reference/shelf/cosh_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-1.0, 0.0, 1.0}));
  out.writeln(values.cosh());
  return 0;
}
```

Output

```text
0  1.543080635
1  1
2  1.543080635
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/cosh_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{-1, 0, 1, 2}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.cosh());
  return 0;
}
```

Output

```text
0  1.543080635
1  NULL
2  1.543080635
3  3.762195691
ptype: Series
```
<!-- /example -->

### Example 3

The value is never below 1 and grows like e^|x| / 2.

<!-- example: table/reference/shelf/cosh_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({10.0, -10.0, 1e-9}));
  out.writeln(edge.cosh());
  return 0;
}
```

Output

```text
0  11013.23292
1  11013.23292
2  1
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/cosh_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.cosh());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::cosh is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::sinh`](sinh.md): the hyperbolic sine.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="cos.html">
    <span class="label">Previous</span>
    <span class="title">cos</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>
