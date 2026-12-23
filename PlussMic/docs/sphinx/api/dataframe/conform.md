<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: a5b738f01fb3 -->

# DataFrame::conform

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::conform(const DataFrame& other) const
```

## What It Does

Reshapes this frame to structurally match `other`, in two steps: first, its features
are reordered (never renamed or dropped) to exactly match `other.features()`'s name
order — this requires both frames to have the *same number* of features, and every
name in `other`'s feature list must exist verbatim on this frame, or the call throws.
Second, the reordered frame's cases are reindexed to `other`'s exact case-label order,
via the same by-label matching [`align()`](align.md) uses (with no `fill`, so any
label present in `other` but absent from this frame becomes a `NULL` row).

`conform()` is the one-call version of "make my frame line up with this other frame's
shape" — useful right before an operation like [`land()`](land.md)/[`rand()`](rand.md)
that checks structural correspondence (feature order and case count) rather than
matching by label itself, or simply to present two related frames with an identical
row and column order for a side-by-side report.

- Both frames must have exactly the same number of features, and every name in
  `other`'s feature list must already exist on this frame — `conform()` reorders, it
  never introduces or drops features the way [`align()`](align.md)'s `AlignSpec` can.
- A duplicate name in `other`'s feature list throws
  `"DataFrame::conform: duplicate feature in target '<name>'"`, and a name that
  doesn't exist on this frame throws `"DataFrame::conform: missing feature '<name>'"`.
  In practice, only the second is reachable through normal construction: a real
  `DataFrame` can never actually hold two columns with the same name in the first
  place (attempting it throws `"DataFrame: duplicate column name '<name>'"` at
  construction time), so `other.features()` can never itself contain a duplicate by
  the time `conform()` sees it.
- Case reindexing follows exactly the same by-label, no-fill rules as
  [`DataFrame::align(new_label)`](align.md) — a case label present in `other` but
  absent from this frame becomes a `NULL` row rather than an error.
- `conform()` is purely structural — it never combines or merges values between the
  two frames the way [`combine()`](combine.md) does.

## Parameters

**other** (`const DataFrame&`)

The reference frame whose structure (feature order and case-label order) this frame
should be reshaped to match. `other`'s own *values* are irrelevant to the result —
only its `features()` list and `label().values()` axis are consulted.

## Returns

`DataFrame`
    A new frame with `other`'s feature order and `other`'s case order. Feature count
    must match `other`'s exactly; case labels absent from this frame appear as `NULL`
    rows, matching `align()`'s no-fill behavior.

## Errors

Raises `pluss::Error` when the other frame does not line up with this one (different shape or feature count); or when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Reorder features and rows to match a reference frame with a different column order and a different (reordered) subset of case labels.

<!-- example: table/reference/dataframe/conform_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto raw = DataFrame({
      {"b", Shelf(pluss::make_series({1, 2, 3}))},
      {"a", Shelf(pluss::make_series({10, 20, 30}))},
      {"c", Shelf(pluss::make_note({"p", "q", "r"}))},
  }, Shelf(pluss::make_note({"x", "y", "z"})));
  std::cout << raw; std::cout << "\n";
  auto reference = DataFrame({
      {"a", Shelf(pluss::make_series({0, 0, 0}))},
      {"b", Shelf(pluss::make_series({0, 0, 0}))},
      {"c", Shelf(pluss::make_note({"", "", ""}))},
  }, Shelf(pluss::make_note({"z", "x", "y"})));

  auto conformed = raw.conform(reference);
  std::cout << conformed; std::cout << "\n";
  return 0;
}
```

Output

```text
=======================
     | b     a     c   
-----------------------
x    | 1     10    p   
y    | 2     20    q   
z    | 3     30    r   
-----------------------
[3 cs x 3 feat]
=======================
     | a     b     c   
-----------------------
z    | 30    3     r   
x    | 10    1     p   
y    | 20    2     q   
-----------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

A case label present in `other` but absent from this frame becomes a `NULL` row, following the same no-fill rule as `align(new_label)`.

<!-- example: table/reference/dataframe/conform_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw2 = DataFrame({
      {"a", Shelf(pluss::make_series({1, 2}))},
      {"b", Shelf(pluss::make_series({10, 20}))},
  }, Shelf(pluss::make_note({"x", "y"})));

  auto reference2 = DataFrame({
      {"a", Shelf(pluss::make_series({0, 0, 0}))},
      {"b", Shelf(pluss::make_series({0, 0, 0}))},
  }, Shelf(pluss::make_note({"x", "z", "y"})));

  auto conformed2 = raw2.conform(reference2);
  std::cout << conformed2; std::cout << "\n";
  return 0;
}
```

Output

```text
=================
     | a     b   
-----------------
x    | 1     10  
z    | NULL  NULL
y    | 2     20  
-----------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 3

Name a feature in `other` that this frame doesn't have, to see the call throw.

<!-- example: table/reference/dataframe/conform_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw2 = DataFrame({
      {"a", Shelf(pluss::make_series({1, 2}))},
      {"b", Shelf(pluss::make_series({10, 20}))},
  }, Shelf(pluss::make_note({"x", "y"})));
  try {
    auto bad_reference = DataFrame({
        {"a", Shelf(pluss::make_series({0, 0}))},
        {"c", Shelf(pluss::make_series({0, 0}))},
    }, Shelf(pluss::make_note({"x", "y"})));
    auto out = raw2.conform(bad_reference);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::conform: missing feature 'c'
```
<!-- /example -->

### Example 4

An error: two frames that do not line up.

<!-- example: table/reference/dataframe/conform_4.cpp -->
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
    auto r = df.conform(other);
    std::cout << "conform: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::conform: both frames must have same feature count
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/conform_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto raw2 = DataFrame({
      {"a", Shelf(pluss::make_series({1, 2}))},
      {"b", Shelf(pluss::make_series({10, 20}))},
  }, Shelf(pluss::make_note({"x", "y"})));

  auto reference2 = DataFrame({
      {"a", Shelf(pluss::make_series({0, 0, 0}))},
      {"b", Shelf(pluss::make_series({0, 0, 0}))},
  }, Shelf(pluss::make_note({"x", "z", "y"})));
  DataFrame bad;
  try {
    auto conformed2 = bad.conform(reference2);
  } catch (const pluss::Error& e) {
    std::cout << "conform: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
conform: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::align`](align.md): the lower-level, single-axis alignment primitive
  `conform()`'s case-reindexing step is built on.
- [`DataFrame::combine`](combine.md): actually merge two frames' values together,
  once they're already structurally compatible.
- [`DataFrame::reorder`](reorder.md): reorder features by an explicit name list
  without also touching the case axis.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="compare.html">
    <span class="label">Previous</span>
    <span class="title">compare</span>
  </a>
  <a class="next-link" href="contingency.html">
    <span class="label">Next</span>
    <span class="title">contingency</span>
  </a>
</div>

