<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f8fbd8c67f53 -->

# DataFrame::has

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::has(double value) const
DataFrame DataFrame::has(std::string_view value) const
DataFrame DataFrame::has(const Shelf& values) const
```

## What It Does

A per-cell membership check, returning a boolean-valued frame the same shape as the
source.

```{important} has(double) and has(string_view) are just eq() by another name
`has(84.0)` and `has("Ada")` are implemented as plain calls to
[`eq(84.0)`](eq.md)/`eq("Ada")` — there is no added value over calling `eq()`
directly for a single value. The real reason to reach for `has()` is the `Shelf`
overload below, which `eq()` cannot do.
```

`has(const Shelf& values)` is the genuinely distinct overload: it checks each cell
against a whole **set** of candidate values, marking `true` if the cell matches *any*
of them — an "is this value one of these?" check, rather than "does this value equal
one specific thing?".

- `has(double)`/`has(std::string_view)` are plain aliases for [`eq()`](eq.md) — prefer
  calling `eq()` directly for single-value checks; reach for `has()` specifically for
  the `Shelf` (set-membership) overload.
- A null entry in the `values` candidate set never matches anything, including a
  null cell — nulls in `values` are simply skipped.
- A null cell in the source frame produces `NULL` in the result, not `false`, matching
  [`eq()`](eq.md)'s missing-value propagation.

## Parameters

**value** (`double` or `std::string_view`)

A single value, broadcast against every numeric (for `double`) or `Note`-kind (for
`std::string_view`) feature. Equivalent to calling [`eq()`](eq.md) with the same
argument.

**values** (`const Shelf&`)

A set of candidate values to check membership against. Each cell in the frame reports
`true` if it equals *any* valid (non-null) entry in `values`; null entries in
`values` are skipped and never match anything, including a null cell.

## Returns

`DataFrame`
    A new frame, same shape as the source, where every feature holds `true`/`false`
    according to whether that cell matches `value` (or any entry in `values`).

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Check membership against a small set of candidate values.

<!-- example: table/reference/dataframe/has_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"status", pluss::make_note({"shipped", "pending", "cancelled", "shipped", "returned"})},
  }, pluss::make_note({"o1", "o2", "o3", "o4", "o5"}));

  auto closed_states = Shelf(pluss::make_note({"shipped", "cancelled"}));
  auto out = orders.has(closed_states);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=============
     | status
-------------
o1   | true  
o2   | false 
o3   | true  
o4   | true  
o5   | false 
-------------
[5 cs x 1 feat]
```
<!-- /example -->

### Example 2

`has(84.0)` produces the same result as `eq(84.0)`.

<!-- example: table/reference/dataframe/has_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz", pluss::make_series({84.0, 90.0, 84.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));

  auto out_has = scores.has(84.0);
  std::cout << out_has; std::cout << "\n";
  return 0;
}
```

Output

```text
============
     | quiz 
------------
s1   | true 
s2   | false
s3   | true 
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/has_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = DataFrame({
      {"quiz", pluss::make_series({84.0, 90.0, 84.0})},
  }, pluss::make_note({"s1", "s2", "s3"}));
  DataFrame bad;
  try {
    auto out_has = bad.has(84.0);
  } catch (const pluss::Error& e) {
    std::cout << "has: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
has: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::eq`](eq.md): the single-value equality this method's scalar overloads
  delegate to.
- [`DataFrame::isnull`](isnull.md) / [`DataFrame::notnull`](notnull.md): membership
  checks against missingness specifically, rather than a value set.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="gt.html">
    <span class="label">Previous</span>
    <span class="title">gt</span>
  </a>
  <a class="next-link" href="head.html">
    <span class="label">Next</span>
    <span class="title">head</span>
  </a>
</div>

