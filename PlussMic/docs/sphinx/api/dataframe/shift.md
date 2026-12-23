<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0e5f956a12bf -->

# DataFrame::shift

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrame DataFrame::shift(std::int64_t periods = 1) const
```

## What It Does

Shifts every feature's values down (or up) by `periods` positions along the case axis
— case `i`'s new value becomes whatever was at case `i - periods` before the shift,
with `NULL` filling in the positions that have no source row to pull from. This is
the standard "lag/lead" primitive: a positive `periods` produces a lag (each row now
shows an earlier row's value; the first `periods` rows become `NULL`), a negative
`periods` produces a lead (each row shows a later row's value; the last `|periods|`
rows become `NULL`).

`shift()` carries no feature selector of its own: it always shifts every feature on
the current frame. Narrow to one or a few features first with
[`features()`](features.md) when only some columns should shift — recombine with
[`update()`](update.md) afterward if the untouched features need to survive alongside
the shifted result.

- `periods = 0` (not the default) or an empty frame both return `*this` unchanged
  rather than doing any work.
- `shift()` never reorders case labels — only the feature values move; the case
  axis stays exactly as it was.
- Shifting a `Note` feature fills the vacated positions with a missing (`NULL`)
  text value, the same missing-value convention used across every other kind.
- `shift()` has no feature selector of its own — narrow with
  [`features()`](features.md) first to shift a subset, and recombine with
  [`update()`](update.md) to preserve the untouched features (Example 1).

## Parameters

**periods** (`std::int64_t`, default `1`)

How many positions to shift by. Positive values move values downward (lag):
case `i` becomes case `i - periods`'s old value, and the first `periods` rows become
`NULL`. Negative values move values upward (lead), with `NULL` filling the last
`|periods|` rows instead.

## Returns

`DataFrame`
    A new frame, same shape as the (possibly `features()`-narrowed) source, with every
    feature's values shifted and `NULL`-padded at the vacated end.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Shift one selected feature, then merge it back so the rest of the frame is untouched.

<!-- example: table/reference/dataframe/shift_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  std::cout << orders; std::cout << "\n";
  auto shifted_sales_only = orders.features({"sales"}).shift(2);
  std::cout << shifted_sales_only; std::cout << "\n";

  auto shifted_sales = orders.update(shifted_sales_only);
  std::cout << shifted_sales; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tema  
2    | 3     90     Kumasi
--------------------------
[3 cs x 3 feat]
============
     | sales
------------
0    | NULL 
1    | NULL 
2    | 100  
------------
[3 cs x 1 feat]
==========================
     | id    sales  city  
--------------------------
0    | 1     100    Accra 
1    | 2     120    Tema  
2    | 3     100    Kumasi
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Shift every feature by the same amount.

<!-- example: table/reference/dataframe/shift_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto shifted_all = orders.shift(2);
  std::cout << shifted_all; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | id    sales  city 
-------------------------
0    | NULL  NULL   NULL 
1    | NULL  NULL   NULL 
2    | 1     100    Accra
-------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

A negative `periods` shifts upward (a lead) instead.

<!-- example: table/reference/dataframe/shift_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  auto led = orders.shift(-1);
  std::cout << led; std::cout << "\n";
  return 0;
}
```

Output

```text
==========================
     | id    sales  city  
--------------------------
0    | 2     120    Tema  
1    | 3     90     Kumasi
2    | NULL  NULL   NULL  
--------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/shift_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
      {"city",  Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}))},
  });
  DataFrame bad;
  try {
    auto led = bad.shift(-1);
  } catch (const pluss::Error& e) {
    std::cout << "shift: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
shift: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::ts`](ts.md): `ts().lag(periods)` is equivalent to this method scoped
  to numeric features, as part of the broader time-series accessor.
- [`DataFrame::cumsum`](cumsum.md), [`DataFrame::scan`](scan.md): other case-axis
  running computations, rather than a plain positional shift.
- [`DataFrame::fillnull`](fillnull.md): resolve the `NULL`s a shift introduces, if a
  gap at the edge should not appear at all.
- [`DataFrame::features`](features.md), [`DataFrame::update`](update.md): narrow to a
  feature subset before shifting, then merge the result back into the full frame.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="shape.html">
    <span class="label">Previous</span>
    <span class="title">shape</span>
  </a>
  <a class="next-link" href="show.html">
    <span class="label">Next</span>
    <span class="title">show</span>
  </a>
</div>

