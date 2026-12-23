<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2cc7e73e7ef2 -->

# DataFrame::ge

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::ge(double other) const
DataFrame DataFrame::ge(std::string_view other) const
DataFrame DataFrame::ge(const DataFrame& other) const
DataFrame DataFrame::ge(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::ge(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::ge(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::ge(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The ordering relation "greater than or equal to", returning a boolean-valued frame the
same shape as the source. `ge()` shares the same scalar/string/`DataFrame`/`Shelf`
operand shapes as [`eq()`](eq.md) — see `eq()`'s "What It Does" for the full
explanation.

```{important} ge() has no independent implementation
Every `ge()` overload is a thin wrapper: `frame.ge(other, ...)` always calls straight
through to [`gt(other, ..., /* strict = */ false)`](gt.md). There is no `strict`
parameter on `ge()` itself — if you need the strict "greater than" relation on the
same call site, use [`gt()`](gt.md) directly instead.
```

- `ge()` always delegates to [`gt(other, false)`](gt.md); there is no separate code
  path and no `strict` parameter on `ge()` itself.
- A cell compared against a missing value on either side is `NULL`, not `false`,
  matching [`eq()`](eq.md).
- Shares its full comparison-family overload shape with [`eq()`](eq.md), [`ne()`](ne.md),
  [`lt()`](lt.md), [`le()`](le.md), and [`gt()`](gt.md).

## Parameters

**other**

The right-hand operand: `double`, `std::string_view` (`Note`-kind features only),
`const DataFrame&`, or `const Shelf&` (broadcast per `axis`). See [`eq()`](eq.md) for
the full breakdown.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`eq()`](eq.md)'s `axis`.

**options** (`AlignOptions`, optional)

Same meaning as [`eq()`](eq.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, where every feature holds `true`/`false`
    according to whether that cell is greater than or equal to `other`. A cell compared
    against a missing value on either side is itself missing (`NULL`), matching
    [`eq()`](eq.md).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

"Greater than or equal to" against a scalar threshold.

<!-- example: table/reference/dataframe/ge_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.ge(84.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | quiz  final
------------------
s1   | true  true 
s2   | true  true 
s3   | true  false
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Broadcast one text value against a `Note`-kind feature — lexicographic comparison, same ordering `std::string` itself uses.

<!-- example: table/reference/dataframe/ge_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = DataFrame({
      {"name", pluss::make_note({"Ada", "Bola", "Ada"})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_names = names.ge("Bola");
  std::cout << out_names; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | name 
------------
s1   | false
s2   | true 
s3   | false
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Compare two frames cell by cell once they share the same structure.

<!-- example: table/reference/dataframe/ge_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto changed = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 83.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_frames = scores.ge(changed);
  std::cout << out_frames; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | quiz  final
------------------
s1   | true  true 
s2   | true  true 
s3   | true  true 
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

Compare against a `Shelf` with one value per feature — `quiz` checked against `84`, `final` checked against `88`.

<!-- example: table/reference/dataframe/ge_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto thresholds = Shelf(pluss::make_series({84.0, 88.0}));
  auto out_shelf = scores.ge(thresholds);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
==================
     | quiz  final
------------------
s1   | true  false
s2   | true  true 
s3   | true  false
------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/ge_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = DataFrame({
      {"name", pluss::make_note({"Ada", "Bola", "Ada"})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  DataFrame bad;
  try {
    auto out_names = bad.ge("Bola");
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::gt`](gt.md): the strict relation this method delegates to, and where the
  `strict` parameter actually lives.
- [`DataFrame::le`](le.md): the mirror-image ordering relation.
- [`DataFrame::eq`](eq.md): the full explanation of this comparison family's shared
  operand shapes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>

