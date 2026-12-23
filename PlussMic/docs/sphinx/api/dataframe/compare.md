<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 8b3147e9f2c7 -->

# DataFrame::compare

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::compare(double other) const
DataFrame DataFrame::compare(const DataFrame& other) const
DataFrame DataFrame::compare(const DataFrame& other, const AlignOptions& options) const
DataFrame DataFrame::compare(const Shelf& other, Axis axis = Axis::Feature) const
DataFrame DataFrame::compare(const Shelf& other, Axis axis, const AlignOptions& options) const
DataFrame DataFrame::compare(const Shelf& other, const AlignOptions& options, Axis axis = Axis::Feature) const
```

## What It Does

A plain alias for [`ne()`](ne.md): every `compare()` overload forwards straight
through to the matching `ne()` overload with the same arguments, with no independent
behavior of its own. It exists as an alternate, more generic-sounding name for the
same not-equal comparison — some call sites read more naturally as "compare this
frame against a baseline" than "check where it's not-equal to a baseline," even though
the two produce byte-for-byte identical results.

```{important} compare() is ne(), not a general comparator
Despite the generic name, `compare()` does not let you choose which relation to
evaluate — it is hardwired to not-equal. For any other relation, call
[`eq()`](eq.md), [`lt()`](lt.md), [`le()`](le.md), `gt()`, or `ge()` directly.
```

- There is no `std::string_view` overload here, unlike the rest of the comparison
  family — text comparison must go through [`ne()`](ne.md) (or [`eq()`](eq.md))
  directly.
- Missing-value propagation is identical to [`ne()`](ne.md): a cell compared against a
  missing value on either side is itself missing (`NULL`), not `false`.

## Parameters

**other**

The right-hand operand: `double` (numeric scalar), `const DataFrame&` (aligned
frame-to-frame), or `const Shelf&` (broadcast per `axis`). Identical in every respect
to [`ne()`](ne.md)'s `other` — there is no `std::string_view` overload for
`compare()`, unlike `ne()`, `eq()`, `lt()`, `le()`, `gt()`, and `ge()`.

**axis** (`Axis`, default `Axis::Feature`, Shelf overloads only)

Same meaning as [`eq()`](eq.md)'s `axis`.

**options** (`AlignOptions`, optional)

Same meaning as [`eq()`](eq.md)'s `options`.

## Returns

`DataFrame`
    A new frame, same shape as the source, where every feature holds `true`/`false`
    according to whether that cell differs from `other` — identical to what
    [`ne(other)`](ne.md) would return for the same arguments.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

`compare()` and `ne()` produce byte-for-byte identical results.

<!-- example: table/reference/dataframe/compare_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.compare(84.0);
  std::cout << out; std::cout << "\n";
  auto out_ne = scores.ne(84.0);
  std::cout << out_ne; std::cout << "\n";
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

The `Shelf` overload's `axis` parameter, left at its default `Axis::Feature`: one threshold value per feature, broadcast down every case in that column.

<!-- example: table/reference/dataframe/compare_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto per_feature = Shelf(pluss::make_series({84.0, 88.0}));
  auto out_feature = scores.compare(per_feature);
  std::cout << out_feature; std::cout << "\n";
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

### Example 3

The same `Shelf` overload with `axis = Axis::Case`: one threshold value per case instead, broadcast across every feature in that row.

<!-- example: table/reference/dataframe/compare_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto per_case = Shelf(pluss::make_series({84.0, 90.0, 72.0}));
  auto out_case = scores.compare(per_case, Axis::Case);
  std::cout << out_case; std::cout << "\n";
  return 0;
}
```

Output

```text
===================
     | quiz   final
-------------------
s1   | false  false
s2   | false  true 
s3   | true   false
-------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/compare_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto df = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0, 3.0}))},
      {"city", Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
      {"units", Shelf(pluss::make_series({2.0, 5.0, 1.0}))},
  });
  auto other = DataFrame({
      {"id", Shelf(pluss::make_series({1.0, 2.0}))},
      {"units", Shelf(pluss::make_series({9.0, 9.0}))},
  });
  try {
    auto r = df.compare(other);
    std::cout << "compare: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::compare(DataFrame): positional frame alignment requires identical shape (lhs=(3, 3), rhs=(2, 2))
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/compare_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz",  pluss::make_series({84.0, 90.0, 84.0})},
      {"final", pluss::make_series({84.0, 88.0, 72.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto per_feature = Shelf(pluss::make_series({84.0, 88.0}));
  DataFrame bad;
  try {
    auto out_feature = bad.compare(per_feature);
  } catch (const pluss::Error& e) {
    std::cout << "compare: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
compare: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ne`](ne.md): the method `compare()` forwards to, and the canonical name
  to reach for.
- [`DataFrame::eq`](eq.md): the full explanation of this comparison family's shared
  operand shapes.
- `Shelf::compare`: the lower-level typed comparison surface this ultimately reduces
  to on each column.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="combine.html">
    <span class="label">Previous</span>
    <span class="title">combine</span>
  </a>
  <a class="next-link" href="conform.html">
    <span class="label">Next</span>
    <span class="title">conform</span>
  </a>
</div>

