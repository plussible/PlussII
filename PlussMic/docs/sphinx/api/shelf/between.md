<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5841168ee47b -->

# Shelf::between

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::between(double a, double b, bool inclusive = false) const
Shelf Shelf::between(double a, double b, bool include_left, bool include_right) const
Shelf Shelf::between(std::string_view lo, std::string_view hi, bool inclusive = true) const
Shelf Shelf::between(std::string_view lo, std::string_view hi, bool include_left, bool include_right) const
Shelf Shelf::between(const Shelf& lo, const Shelf& hi, bool inclusive = true) const
Shelf Shelf::between(const Shelf& lo, const Shelf& hi, bool include_left, bool include_right) const
```

## What It Does

Tests whether each element falls inside an interval, returning one boolean per row — the
interval-membership counterpart to chaining two [`compare()`](compare.md) calls with a
logical AND (which, internally, is exactly what `between()` does). It supports three bound
styles:

- **Numeric scalar bounds** (`double a, double b`) — requires a numeric `Series`-kind
  shelf; throws otherwise.
- **Temporal/text scalar bounds** (`std::string_view lo, std::string_view hi`) — requires a
  `Timeline`- or `TimeIndex`-kind shelf; the literals are parsed as timestamps.
- **Rowwise bounds** (`const Shelf& lo, const Shelf& hi`) — a different lower and upper
  bound per row, useful for grading bands or per-row tolerance envelopes.

Every style accepts either a single `inclusive` flag (shared by both boundaries) or two
independent `include_left`/`include_right` flags for asymmetric boundaries. If the lower
bound is numerically or temporally greater than the upper bound, `between()` swaps them
(and their corresponding `include_*` flags) rather than returning all-`false`.

```{important} The one-flag `inclusive` shorthand defaults differently per overload family
The numeric-scalar overload defaults to `inclusive = false` (an **open** interval); the
temporal/text-scalar and rowwise-`Shelf` overloads both default to `inclusive = true` (a
**closed** interval). This asymmetry is real, not a typo — pass the flag explicitly if you
want to be certain rather than relying on the default. See Examples 1 and 5.
```

- The one-flag `inclusive` shorthand's **default value differs by overload family** —
  `false` for the numeric-scalar overload, `true` for the temporal/text-scalar and
  rowwise-`Shelf` overloads. Pass the flag explicitly if you want the interval closure to
  be self-documenting at the call site.
- If the lower bound is greater than the upper bound, `between()` swaps them (and their
  `include_*` flags) rather than returning `false` for every row.
- Equivalent to two chained [`compare()`](compare.md) calls combined with a logical AND —
  `(*this >= lo) & (*this <= hi)`, with the operators adjusted per the inclusion flags.

## Parameters

**a**, **b** (`double`)

Lower and upper scalar numeric bounds. Requires a numeric `Series`-kind shelf.

**lo**, **hi** (`std::string_view`)

Lower and upper scalar temporal literals, parsed the same way
[`compare()`](compare.md)'s text overload parses them against a temporal shelf.
Requires a `Timeline`- or `TimeIndex`-kind shelf.

**lo**, **hi** (`const Shelf&`)

Lower- and upper-bound shelves, applied element by element (row `i`'s value is tested
against `lo`'s and `hi`'s row `i`).

**inclusive** (`bool`)

Shared boundary closure: `true` closes both boundaries (`>=`/`<=`), `false` opens both
(`>`/`<`). Default differs by overload family — see the important callout above.

**include_left**, **include_right** (`bool`)

Independent boundary closure — `include_left` controls the lower bound, `include_right`
the upper bound. Use this form when the two boundaries need different treatment.

## Returns

`Shelf`
    A `Series`-kind shelf of `Bool` values, one interval-membership result per row.

## Errors

Raises `pluss::Error` when the shelf holds a kind of value this call does not accept (for example text where numbers are required); or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Numeric bounds with the default `inclusive` — note that the default is **`false`** here, so values sitting exactly on either boundary are excluded.

<!-- example: table/reference/shelf/between_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0}));

  auto out = scores.between(10.0, 30.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

Numeric bounds with shared inclusion explicitly requested — now the boundary values are included.

<!-- example: table/reference/shelf/between_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));

  auto out = scores.between(20.0, 40.0, true);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  true
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 3

Numeric bounds with asymmetric boundaries — lower open, upper closed.

<!-- example: table/reference/shelf/between_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));

  auto out = scores.between(20.0, 40.0, false, true);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  true
4  false
ptype: Series
```
<!-- /example -->

### Example 4

Temporal scalar bounds with shared inclusion, explicitly requested.

<!-- example: table/reference/shelf/between_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto dates = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z",
      "2024-01-02T00:00:00Z",
      "2024-01-03T00:00:00Z",
  }));

  auto out = dates.between("2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z", true);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 5

Temporal scalar bounds with the default `inclusive` — the default here is **`true`**, the opposite of the numeric overload's default in Example 1.

<!-- example: table/reference/shelf/between_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto dates = Shelf(pluss::make_timeline({
      "2024-01-01T00:00:00Z",
      "2024-01-05T00:00:00Z",
  }));

  auto out = dates.between("2024-01-01T00:00:00Z", "2024-01-05T00:00:00Z");
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
ptype: Series
```
<!-- /example -->

### Example 6

Rowwise lower and upper bound shelves — a different interval per row, useful for tolerance bands.

<!-- example: table/reference/shelf/between_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto lower = Shelf(pluss::make_series({10.0, 20.0, 35.0, 35.0, 45.0}));
  auto upper = Shelf(pluss::make_series({15.0, 25.0, 35.0, 45.0, 50.0}));

  auto out = scores.between(lower, upper, true);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  true
4  true
ptype: Series
```
<!-- /example -->

### Example 7

Calling the numeric-scalar overload on a non-`Series` shelf throws.

<!-- example: table/reference/shelf/between_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto notes = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto out = notes.between(1.0, 2.0);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::between(double,double,...): requires Series payload; use temporal overloads for date/time shelves
```
<!-- /example -->

### Example 8

An error: a text shelf where a numeric one is required.

<!-- example: table/reference/shelf/between_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = t.between(1.0,2.0);
    std::cout << "between: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::between(double,double,...): requires Series payload; use temporal overloads for date/time shelves
```
<!-- /example -->

### Example 9

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/between_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  Shelf bad;
  try {
    auto out = bad.between(20.0, 40.0, true);
  } catch (const pluss::Error& e) {
    std::cout << "between: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
between: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::ge`](ge.md) and [`Shelf::le`](le.md): spell out the lower- and upper-bound
  tests manually when you want them as two separate results instead of one combined AND.
- [`Shelf::compare`](compare.md): the general comparison surface `between()` is built from.
- [`Shelf::bucketize`](bucketize.md): assign each value to a labeled bin instead of a
  single in/out test.
- [`DataFrame::filter`](../dataframe/filter.md): use the boolean result as a row mask
  inside a frame workflow.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="astype.html">
    <span class="label">Previous</span>
    <span class="title">astype</span>
  </a>
  <a class="next-link" href="bfill.html">
    <span class="label">Next</span>
    <span class="title">bfill</span>
  </a>
</div>

