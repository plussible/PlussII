<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2bc39e384e92 -->

# Shelf::asin

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::asin() const
```

## What It Does

Applies the inverse sine, in radians between -π/2 and π/2 to every element. Requires the shelf to be `Series`-kind. A non-floating scalar type (integer, bool) is promoted to `Float64` before the function is computed; a floating type keeps its width.

- Requires the calling shelf to be `Series`-kind.
- Integer/bool input is promoted to `Float64` automatically before computing.
- A value outside [-1, 1] gives `NaN`. It never throws on a value outside the function's domain.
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

Inverse sines at the ends of the domain and in between.

<!-- example: table/reference/shelf/asin_1.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto values = Shelf(pluss::make_series({-1.0, 0.0, 0.5, 1.0}));
  out.writeln(values.asin());
  return 0;
}
```

Output

```text
0  -1.570796327
1  0
2  0.5235987756
3  1.570796327
ptype: Series
```
<!-- /example -->

### Example 2

Integer input is read as `Float64`, and the `NULL` cell stays `NULL`.

<!-- example: table/reference/shelf/asin_2.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto counts = Shelf(pluss::make_series(std::vector<std::int64_t>{-1, 0, 1, 1}), pluss::make_series(std::vector<bool>{true, false, true, true}));
  out.writeln(counts.asin());
  return 0;
}
```

Output

```text
0  -1.570796327
1  NULL
2  1.570796327
3  1.570796327
ptype: Series
```
<!-- /example -->

### Example 3

A value outside [-1, 1] has no inverse sine, so it becomes `NaN`.

<!-- example: table/reference/shelf/asin_3.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto edge = Shelf(pluss::make_series({2.0, -2.0, 1.0000001}));
  out.writeln(edge.asin());
  return 0;
}
```

Output

```text
0  NaN
1  NaN
2  NaN
ptype: Series
```
<!-- /example -->

### Example 4

A text shelf is refused with a `pluss::Error`.

<!-- example: table/reference/shelf/asin_4.cpp -->
```cpp
#include <pluss/pluss.h>
#include <pluss/tils/kit/output.h>

int main() {
  using namespace pluss::table;
  pluss::tils::OutputEngine out;
  auto words = Shelf(pluss::make_note(std::vector<std::string>{"a", "b"}));
  try {
    out.writeln(words.asin());
  } catch (const pluss::Error& e) {
    out.writeln(e.message());
  }
  return 0;
}
```

Output

```text
Shelf::asin is only valid for Series payload
```
<!-- /example -->

## See Also

- [`Shelf::acos`](acos.md): the inverse cosine.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="as_timeline.html">
    <span class="label">Previous</span>
    <span class="title">as_timeline</span>
  </a>
  <a class="next-link" href="astype.html">
    <span class="label">Next</span>
    <span class="title">astype</span>
  </a>
</div>
