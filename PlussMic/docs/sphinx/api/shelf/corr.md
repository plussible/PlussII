<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1040e58e9f8c -->

# Shelf::corr

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
double Shelf::corr(const Shelf& other, ShelfCorrMethod method = ShelfCorrMethod::Pearson) const
```

## What It Does

Computes the correlation between this shelf and `other`, as a plain `double`
(unlike most of the reduction family, this one doesn't return a
`ShelfValue`). Three methods are available:

- **`Pearson`** (the default): ordinary linear correlation — sensitive to the
  actual shape of the relationship, not just its direction.
- **`Spearman`**: rank correlation — correlates the *ranks* of the two
  shelves instead of their raw values, so it only cares whether the
  relationship is monotonic, not whether it's linear.
- **`KendallTau`**: rank-concordance correlation — a different, more
  robust-to-outliers measure of monotonic association.

Both shelves must be numeric `Series`, or it throws. If either shelf has
explicit case labels, the two are first **aligned by case label** rather than
raw position — see the important callout below, since this changes the result
compared to a naive positional pairing. After alignment, missing/non-finite
entries in either shelf are excluded pairwise (a position missing in *either*
shelf drops that pair from both). If fewer than 2 valid pairs remain, or
either shelf has zero variance across its valid pairs, the result is `NaN`
(never thrown).

```{important} case-label alignment changes the result
If both shelves carry explicit case labels, `corr()` (and
[`covar()`](covar.md)/[`corr_with()`](corr_with.md)) pairs entries by
*matching label*, not by raw position — the same way two `DataFrame` columns
with mismatched row order still combine correctly. Two shelves of equal length
with no explicit labels pair positionally instead. Example 3 below shows how
different these two outcomes can be for the same underlying data.
```

- If either shelf carries explicit case labels, pairing is by matching label,
  not raw position — see the important callout above.
- Missing or non-finite entries are excluded pairwise; a position missing in
  either shelf drops that pair from both.
- Returns `NaN` (never throws) for fewer than 2 valid pairs or zero variance
  in either side.
- Restricted to numeric `Series` payloads; anything else throws
  `"Shelf::corr: both operands must be numeric Series"`.

## Parameters

**other** (`const Shelf&`)

The numeric `Series` shelf to correlate with.

**method** (`ShelfCorrMethod`, default `Pearson`)

`Pearson`, `Spearman`, or `KendallTau`.

## Returns

`double`
    The correlation coefficient in `[-1, 1]`, or `NaN` if there aren't enough
    valid pairs, or either side has zero variance.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Pearson correlation between two related numeric shelves.

<!-- example: table/reference/shelf/corr_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto other = Shelf(pluss::make_series({10.0, 10.0, 35.0, 45.0}));
  auto out = scores.corr(other, ShelfCorrMethod::Pearson);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0.943119
```
<!-- /example -->

### Example 2

Spearman correlation is exactly `1.0` for a perfectly monotonic — but nonlinear — relationship, where Pearson is not.

<!-- example: table/reference/shelf/corr_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto x = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0}));
  auto y = Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0, 25.0})); // y = x^2

  auto pearson = x.corr(y, ShelfCorrMethod::Pearson);
  auto spearman = x.corr(y, ShelfCorrMethod::Spearman);
  std::cout << "pearson: " << pearson << ", spearman: " << spearman;
  return 0;
}
```

Output

```text
pearson: 0.981105, spearman: 1
```
<!-- /example -->

### Example 3

Case-label alignment changes the result compared to raw positional pairing.

<!-- example: table/reference/shelf/corr_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto left = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
      .label().set(Shelf(pluss::make_note({"a", "b", "c"})));
  auto right = Shelf(pluss::make_series({30.0, 10.0, 20.0}))
      .label().set(Shelf(pluss::make_note({"c", "a", "b"})));

  auto aligned = left.corr(right);
  std::cout << aligned; std::cout << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 4

Fewer than 2 valid pairs, or zero variance in either shelf, returns `NaN` rather than throwing.

<!-- example: table/reference/shelf/corr_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out4 = constant.corr(varying);
  std::cout << std::isnan(out4);
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/corr_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  Shelf bad;
  try {
    auto out4 = bad.corr(varying);
  } catch (const pluss::Error& e) {
    std::cout << "corr: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::corr_with`](corr_with.md): the same computation, returned as a
  `ShelfValue` with a `min_count` validity gate instead of a raw `double`.
- [`Shelf::covar`](covar.md): the unnormalized counterpart — covariance
  instead of correlation.
- [`Shelf::rank`](rank.md): the ranking operation Spearman correlation is
  built on.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="compare.html">
    <span class="label">Previous</span>
    <span class="title">compare</span>
  </a>
  <a class="next-link" href="corr_with.html">
    <span class="label">Next</span>
    <span class="title">corr_with</span>
  </a>
</div>

