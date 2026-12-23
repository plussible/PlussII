<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5dda05194ecd -->

# DataFrame::gt

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::gt(double other, bool strict = true) const
DataFrame DataFrame::gt(std::string_view other, bool strict = true) const
DataFrame DataFrame::gt(const DataFrame& other, bool strict = true) const
DataFrame DataFrame::gt(const DataFrame& other, const AlignOptions& options, bool strict = true) const
DataFrame DataFrame::gt(const Shelf& other, Axis axis = Axis::Feature, bool strict = true) const
DataFrame DataFrame::gt(const Shelf& other, Axis axis, const AlignOptions& options, bool strict = true) const
DataFrame DataFrame::gt(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature, bool strict = true) const
```

## What It Does

The ordering relation "greater than", returning a boolean-valued frame the same shape
as the source. `gt()` is the mirror image of [`lt()`](lt.md): same operand shapes, same
`strict` parameter, same comparison-family alignment rules — see [`eq()`](eq.md)'s
"What It Does" for the full explanation of the shared scalar/string/`DataFrame`/`Shelf`
operand shapes.

```{important} ge() is implemented in terms of gt()
Just like [`le()`](le.md) is `lt(other, false)` under the hood, [`ge()`](ge.md) has no
independent implementation: `frame.ge(other)` is literally `frame.gt(other, /* strict =
*/ false)`.
```

- `ge()` has no independent implementation — it is always `gt(other, false)` under the
  hood, mirroring how [`le()`](le.md) delegates to [`lt()`](lt.md).
- A cell compared against a missing value on either side is `NULL`, not `false`,
  matching [`eq()`](eq.md).
- Shares its full comparison-family overload shape with [`eq()`](eq.md), [`ne()`](ne.md),
  [`lt()`](lt.md), [`le()`](le.md), and [`ge()`](ge.md).

## Parameters

**other**

The right-hand operand: `double`, `std::string_view` (`Note`-kind features only),
`const DataFrame&`, or `const Shelf&` (broadcast per `axis`). See [`eq()`](eq.md) for
the full breakdown.

**strict** (`bool`, default `true`)

- `true` (the default): strict "greater than" (`>`) — a cell equal to `other` reports
  `false`.
- `false`: "greater than or equal to" (`>=`) — a cell equal to `other` reports `true`.
  This is exactly what calling [`ge()`](ge.md) does internally.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`eq()`](eq.md)'s `axis`.

**options** (`AlignOptions`, optional)

Same meaning as [`eq()`](eq.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, where every feature holds `true`/`false`
    according to whether that cell is greater than (or, with `strict = false`, greater
    than or equal to) `other`. A cell compared against a missing value on either side
    is itself missing (`NULL`), matching [`eq()`](eq.md).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Strict "greater than" against a scalar threshold.

<!-- example: table/reference/dataframe/gt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.gt(85.0);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | quiz   final
-------------------
s1   | false  false
s2   | true   true 
s3   | false  false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Passing `strict = false` reproduces [`ge()`](ge.md) exactly.

<!-- example: table/reference/dataframe/gt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto out_ge_style = scores.gt(84.0, false);
  std::cout << out_ge_style; std::cout << "\n";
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

### Example 3

Broadcast one text value against a `Note`-kind feature — lexicographic comparison, same ordering `std::string` itself uses.

<!-- example: table/reference/dataframe/gt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = DataFrame({
      {"name", pluss::make_note({"Ada", "Bola", "Ada"})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_names = names.gt("Ada");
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

### Example 4

Compare two frames cell by cell once they share the same structure.

<!-- example: table/reference/dataframe/gt_4.cpp -->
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

  auto out_frames = scores.gt(changed);
  std::cout << out_frames; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | quiz   final
-------------------
s1   | false  false
s2   | false  false
s3   | true   false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

Compare against a `Shelf` with one value per feature — `quiz` checked against `84`, `final` checked against `88`.

<!-- example: table/reference/dataframe/gt_5.cpp -->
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
  auto out_shelf = scores.gt(thresholds);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | quiz   final
-------------------
s1   | false  false
s2   | true   false
s3   | false  false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/gt_6.cpp -->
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
    auto out_names = bad.gt("Ada");
  } catch (const pluss::Error& e) {
    std::cout << "gt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
gt: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ge`](ge.md): the non-strict counterpart, implemented directly in terms
  of this method.
- [`DataFrame::lt`](lt.md) / [`DataFrame::le`](le.md): the mirror-image ordering
  relations.
- [`DataFrame::eq`](eq.md): the full explanation of this comparison family's shared
  operand shapes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="group.html">
    <span class="label">Previous</span>
    <span class="title">group</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>

