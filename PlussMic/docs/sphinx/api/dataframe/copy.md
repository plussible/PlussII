<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: b2d2ce92b989 -->

# DataFrame::copy

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::copy() const
```

## What It Does

Returns a copy-on-write duplicate of the frame: `copy()` is implemented as simply
`return *this;`, so the new handle initially shares the exact same underlying storage
as the source. This is safe and cheap because every mutating operation on a
`DataFrame` — the trailing-underscore methods like [`title_()`](title_.md),
[`rename_()`](rename_.md), and [`set_()`](set_.md) — detaches from shared storage
first if it isn't uniquely owned, transparently cloning before writing. In practice,
this means `copy()` behaves exactly like an independent deep copy from the caller's
point of view: mutating the copy never affects the original, and vice versa. You
never need to reason about the sharing directly — it's an implementation detail that
only exists to make `copy()` (and ordinary handle copies in general) cheap when no
mutation ever happens.

- `copy()` preserves feature order, case labels, title, and case-axis metadata exactly
  alongside every cell value — nothing is normalized or reset.
- The overwhelming majority of `DataFrame`'s own methods are `const` and already
  return a new frame rather than mutating in place, so `copy()` is mainly useful right
  before calling one of the trailing-underscore in-place mutators
  ([`rename_()`](rename_.md), [`title_()`](title_.md), [`set_()`](set_.md),
  [`put_()`](put_.md), [`fillnull_()`](fillnull_.md)) on a value you want to keep a
  pristine original of.
- `copy()` always returns a defined frame if called on a defined frame — see
  [`defined()`](defined.md).

## Parameters

`None`

## Returns

`DataFrame`
    A new handle to the frame's data. Feature order, case labels, title, and every
    cell value are preserved exactly.

## Practical Examples

### Example 1

Copy a frame before downstream experimentation.

<!-- example: table/reference/dataframe/copy_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = DataFrame({
      {"math",    pluss::make_series({80.0, 90.0, 70.0})},
      {"science", pluss::make_series({75.0, 88.0, 92.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out = scores.copy();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
====================
     | math  science
--------------------
s1   | 80    75     
s2   | 90    88     
s3   | 70    92     
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 2

The copy is independent under mutation, even though it started out sharing storage with the source.

<!-- example: table/reference/dataframe/copy_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"math",    pluss::make_series({80.0, 90.0, 70.0})},
      {"science", pluss::make_series({75.0, 88.0, 92.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  auto renamed = scores.copy();
  renamed.rename_("math", "mathematics");

  std::cout << scores.features()[0] << "\n";    // still "math"
  std::cout << renamed.features()[0] << "\n";   // "mathematics"
  return 0;
}
```

Output

```text
math
mathematics
```
<!-- /example -->

### Example 3

Changing the copy leaves the original untouched.

<!-- example: table/reference/dataframe/copy_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto frame = DataFrame({
      {"a", Shelf(pluss::make_series({1.0, 4.0, 9.0}))},
      {"b", Shelf(pluss::make_series({2.0, 3.0, 5.0}))},
  });
  std::cout << frame << "\n";
  auto twin = frame.copy();
  twin.rename_("a", "alpha");
  std::cout << twin << "\n";
  std::cout << frame << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
==================
     | alpha  b   
------------------
0    | 1      2   
1    | 4      3   
2    | 9      5   
------------------
[3 cs x 2 feat]
=================
     | a     b   
-----------------
0    | 1     2   
1    | 4     3   
2    | 9     5   
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

## See Also

- [`DataFrame::equals`](equals.md): verify a copy still matches its source exactly.
- [`DataFrame::rename_`](rename_.md), [`DataFrame::title_`](title_.md): in-place
  mutators where taking a `copy()` first is most useful.
- [`DataFrame::defined`](defined.md): confirm a handle is usable at all.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="contingency.html">
    <span class="label">Previous</span>
    <span class="title">contingency</span>
  </a>
  <a class="next-link" href="corr.html">
    <span class="label">Next</span>
    <span class="title">corr</span>
  </a>
</div>

