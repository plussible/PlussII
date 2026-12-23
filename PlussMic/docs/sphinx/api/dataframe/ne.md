<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 4322456e1936 -->

# DataFrame::ne

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::ne(double other) const
DataFrame DataFrame::ne(std::string_view other) const
DataFrame DataFrame::ne(const DataFrame& other) const
DataFrame DataFrame::ne(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::ne(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::ne(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::ne(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

The negated counterpart of [`eq()`](eq.md): elementwise "not equal", returning a
boolean-valued frame the same shape as the source. `ne()` shares the exact same
overload shape as `eq()` — a scalar, a string, another `DataFrame`, or a `Shelf`
broadcast by `axis` — see `eq()`'s "What It Does" for the full explanation of the
operand shapes and the `axis`/`options` parameters.

- `ne()` is the logical negation of [`eq()`](eq.md), cell for cell, with the one
  exception of missing-value cells, which stay `NULL` under both rather than flipping
  to the opposite boolean.
- Shares its full overload shape and alignment semantics with [`eq()`](eq.md),
  [`lt()`](lt.md), [`le()`](le.md), `gt()`, and `ge()`.

## Parameters

**other**

The right-hand operand: `double` (numeric scalar), `std::string_view` (text value,
`Note`-kind features only), `const DataFrame&` (aligned frame-to-frame), or `const
Shelf&` (broadcast per `axis`). See [`eq()`](eq.md) for the full breakdown.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`eq()`](eq.md)'s `axis`.

**options** (`AlignOptions`, optional)

Same meaning as [`eq()`](eq.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, where every feature holds `true`/`false`
    according to whether that cell differs from `other`. A cell compared against a
    missing value on either side is itself missing (`NULL`), matching [`eq()`](eq.md).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Broadcast one numeric scalar across every numeric feature.

<!-- example: table/reference/dataframe/ne_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.ne(84.0);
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
s3   | false  true 
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

Broadcast one text value against a `Note`-kind feature.

<!-- example: table/reference/dataframe/ne_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto names = DataFrame({
      {"name", pluss::make_note({"Ada", "Bola", "Ada"})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_names = names.ne("Bola");
  std::cout << out_names; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | name 
------------
s1   | true 
s2   | false
s3   | true 
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

Compare two frames cell by cell — only `s3`'s `quiz` value actually differs.

<!-- example: table/reference/dataframe/ne_3.cpp -->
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

  auto out_frames = scores.ne(changed);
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

### Example 4

Compare against a `Shelf` with one value per feature — `quiz` checked against `84`, `final` checked against `88`.

<!-- example: table/reference/dataframe/ne_4.cpp -->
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
  auto out_shelf = scores.ne(thresholds);
  std::cout << out_shelf; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | quiz   final
-------------------
s1   | false  true 
s2   | true   false
s3   | false  true 
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/ne_5.cpp -->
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
    auto out_names = bad.ne("Bola");
  } catch (const pluss::Error& e) {
    std::cout << "ne: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ne: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::eq`](eq.md): the equality relation, and the full explanation of this
  comparison family's shared operand shapes.
- [`DataFrame::lt`](lt.md) / [`DataFrame::le`](le.md): the ordering relations.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ndistinct.html">
    <span class="label">Previous</span>
    <span class="title">ndistinct</span>
  </a>
  <a class="next-link" href="nfeatures.html">
    <span class="label">Next</span>
    <span class="title">nfeatures</span>
  </a>
</div>

