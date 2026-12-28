<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 310e316a992f -->

# Shelf::floor

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::floor() const
```

## What It Does

Applies the largest whole number not above the value to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- A negative fraction rounds down, away from zero. It never throws on a value outside the function's domain.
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

Floors of positive and negative values: a negative value moves down, away from zero.

<!-- example: table/reference/shelf/floor_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({2.7, -2.7, 3.0, -0.5}));
  out.writeln(values.floor());
  return 0;
}
```

Output

```text
0  2
1  -3
2  3
3  -1
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/floor_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{1, 2, 3, 4}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.floor());
  return 0;
}
```

Output

```text
0  1
1  NULL
2  3
3  4
ptype: Series
```
<!-- /example -->

### Example 3

A value just below a whole number floors to the number below it; a value already whole is unchanged.

<!-- example: table/reference/shelf/floor_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({0.9999999, -0.0000001, 1e15}));
  out.writeln(edge.floor());
  return 0;
}
```

Output

```text
0  0
1  -1
2  1e+15
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/floor_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.floor());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::floor is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::ceil`](ceil.md): the smallest whole number not below the value.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="filter.html">
    <span class="label">Previous</span>
    <span class="title">filter</span>
  </a>
  <a class="next-link" href="floordiv.html">
    <span class="label">Next</span>
    <span class="title">floordiv</span>
  </a>
</div>
