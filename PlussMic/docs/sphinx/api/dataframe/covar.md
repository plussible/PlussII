<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 09afa7d273ed -->

# DataFrame::covar

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
DataFrameView DataFrame::covar(const StatisticOptions& options = {}, bool render = false) const
```

## What It Does

Computes the pairwise covariance matrix across the frame's numeric features — the
same square, symmetric, one-row-and-column-per-feature layout as [`corr()`](corr.md),
but reporting raw covariance instead of a normalized `[-1, 1]` correlation coefficient.
The diagonal holds each feature's own variance (covariance with itself); off-diagonal
cell `(i, j)` holds the covariance between feature `i` and feature `j`. Non-numeric
features are silently excluded, exactly as in `corr()`.

Where `corr()` answers "how strongly (and in what direction) do these features move
together, on a fixed `[-1, 1]` scale?", `covar()` answers the same directional
question but on each feature's own original scale — useful when the actual magnitude
of joint variation matters (for example, feeding a covariance matrix into a downstream
statistical model), at the cost of values that aren't directly comparable across
feature pairs with different units or scales.

- Non-numeric features never participate and are never padded into the matrix as
  `NULL` rows/columns — they simply don't appear.
- `ddof = 0` (population) and `ddof = 1` (sample, the default) differ by a constant
  `(n-1)/n` scaling factor for a given pair, assuming the same paired-observation
  count for both.
- Use [`corr()`](corr.md) instead when you want values on a fixed, comparable
  `[-1, 1]` scale rather than each feature's own units.

## Parameters

**options** (`const StatisticOptions&`, default `{}`)

- **`ddof`** (`std::int64_t`, default `1`): "delta degrees of freedom" — the
  covariance sum is divided by `(paired_count - ddof)`. The default `1` gives the
  usual sample covariance (Bessel's correction); `0` gives the population covariance,
  dividing by the raw paired observation count instead. Must be `>= 0`.
- **`min_count`** (`std::int64_t`, default `1`): minimum number of paired,
  non-null observations required before a cell is computed at all; cells that don't
  meet it come back `NULL`. Must be `>= 0`.

**render** (`bool`, default `false`)

Display toggle for the returned `DataFrameView`, following the same convention as
[`head()`](head.md).

## Returns

`DataFrameView`
    A square covariance matrix over the frame's numeric features, in the same feature
    order as [`corr()`](corr.md) would produce for the same frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the sample covariance matrix (the default `ddof = 1`) across every numeric feature, ignoring a non-numeric one.

<!-- example: table/reference/dataframe/covar_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });

  auto out = sample.covar();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=================================================
     | x              y             z            
-------------------------------------------------
x    |  1.666666667    3.333333333  -0.6666666667
y    |  3.333333333    6.666666667  -1.333333333 
z    | -0.6666666667  -1.333333333   1.666666667 
-------------------------------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 2

Switch to population covariance (`ddof = 0`) and see every value shrink by the same `(n-1)/n` ratio.

<!-- example: table/reference/dataframe/covar_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });
  StatisticOptions population_options;
  population_options.ddof = 0;

  auto out = sample.covar(population_options);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
=========================
     | x      y     z    
-------------------------
x    |  1.25   2.5  -0.5 
y    |  2.5    5    -1   
z    | -0.5   -1     1.25
-------------------------
[3 cs x 3 feat]
```
<!-- /example -->

### Example 3

Pass `render = true` and let the returned view print itself, with no explicit `std::cout` at all.

<!-- example: table/reference/dataframe/covar_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });
  sample.covar({}, true);
  std::cout << sample << "\n";
  return 0;
}
```

Output

```text
=================================================
     | x              y             z            
-------------------------------------------------
x    |  1.666666667    3.333333333  -0.6666666667
y    |  3.333333333    6.666666667  -1.333333333 
z    | -0.6666666667  -1.333333333   1.666666667 
-------------------------------------------------
[3 cs x 3 feat]
=============================
     | x     y     z     city
-----------------------------
0    | 1     2     4     A   
1    | 2     4     1     B   
2    | 3     6     3     C   
3    | 4     8     2     D   
-----------------------------
[4 cs x 4 feat]
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/covar_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto sample = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
      {"z", Shelf(pluss::make_series({4.0, 1.0, 3.0, 2.0}))},
      {"city", Shelf(pluss::make_note({"A", "B", "C", "D"}))},
  });
  DataFrame bad;
  try {
    bad.covar({}, true);
  } catch (const pluss::Error& e) {
    std::cout << "covar: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
covar: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::corr`](corr.md): the normalized, unit-free counterpart to this matrix.
- [`DataFrame::corr_with`](corr_with.md): compare against a *different* frame's
  same-named features instead of this frame's own features against each other.
- [`DataFrame::var`](var.md) / [`DataFrame::std`](std.md): the single-feature variance
  and standard deviation this matrix's diagonal generalizes.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="count_kinds.html">
    <span class="label">Previous</span>
    <span class="title">count_kinds</span>
  </a>
  <a class="next-link" href="csmax.html">
    <span class="label">Next</span>
    <span class="title">csmax</span>
  </a>
</div>

