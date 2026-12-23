<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d64731a888e3 -->

# Shelf::corr_with

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfValue Shelf::corr_with(const Shelf& other, ShelfCorrMethod method = ShelfCorrMethod::Pearson, std::int64_t min_count = 1) const
```

## What It Does

Computes the same correlation [`corr()`](corr.md) does, but returns it as a
scalar `ShelfValue` gated by `min_count` instead of a raw `double` — below
`min_count` valid pairs, the result is marked *invalid* rather than returning
`NaN` as a plain, unflagged value. Both shelves must be numeric `Series`; case
labels align the pairing exactly as they do for [`corr()`](corr.md).

```{note} invalid whenever the underlying correlation isn't finite
Beyond the `min_count` gate, the result is also marked invalid whenever the
underlying [`corr()`](corr.md) computation itself doesn't come out to a finite
number — for example, zero variance on either side (every observed value
tied, under any of `Pearson`/`Spearman`/`KendallTau`) produces a `NaN`
correlation, and that `NaN` is caught and reflected in
`.shelf().notnull()` rather than silently passing through as a "valid"
result. You never need to separately guard against a `NaN` hiding behind a
`true` validity flag — check the scalar validity mask and trust it.
```

- `min_count` must be `>= 1`, or it throws `"Shelf::corr_with: min_count must
  be >= 1"`.
- Case-label alignment applies exactly as it does for [`corr()`](corr.md).
- See the important callout above: validity covers both the `min_count` gate
  and whether the underlying correlation itself came out finite, across all
  three methods.
- Both shelves must already share the same platform, or it throws
  `"Shelf::corr_with: operands must share a platform"`.
- Restricted to numeric `Series` payloads; anything else throws
  `"Shelf::corr_with: expected a real numeric Series Shelf"`.

## Parameters

**other** (`const Shelf&`)

The numeric `Series` shelf to correlate with.

**method** (`ShelfCorrMethod`, default `Pearson`)

`Pearson`, `Spearman`, or `KendallTau` — same semantics as
[`corr()`](corr.md).

**min_count** (`std::int64_t`, default `1`)

The smallest number of valid pairs still considered valid. Must be `>=
1`, or it throws.

## Returns

`ShelfValue`
    A scalar `Float64` (or `Float32` off-CPU) holding the correlation
    coefficient.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Same computation as `corr()`, wrapped as a `ShelfValue`.

<!-- example: table/reference/shelf/corr_with_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto other = Shelf(pluss::make_series({10.0, 10.0, 35.0, 45.0}));
  auto out = scores.corr_with(other, ShelfCorrMethod::Pearson, 1);
  std::cout << out.to_dbl();
  return 0;
}
```

Output

```text
0.943119
```
<!-- /example -->

### Example 2

Below `min_count` valid pairs, the result is marked invalid.

<!-- example: table/reference/shelf/corr_with_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({1.0, 2.0}));
  auto small_other = Shelf(pluss::make_series({3.0, 4.0}));
  auto out2 = small.corr_with(small_other, ShelfCorrMethod::Pearson, 5);
  std::cout << out2.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 3

Zero variance on the Pearson path is caught by the validity check — the scalar validity mask is `false`, not just a `NaN` value hiding behind `true`.

<!-- example: table/reference/shelf/corr_with_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out3 = constant.corr_with(varying, ShelfCorrMethod::Pearson, 1);
  std::cout << out3.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

The same zero-variance case under `KendallTau` — the underlying rank correlation is `NaN` (every rank on the constant side ties), and that's caught too, not just the Pearson path.

<!-- example: table/reference/shelf/corr_with_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto constant = Shelf(pluss::make_series({5.0, 5.0, 5.0}));
  auto varying = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto out4 = constant.corr_with(varying, ShelfCorrMethod::KendallTau, 1);
  std::cout << out4.shelf().notnull().as_series().host<bool>()[0];
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/corr_with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto small = Shelf(pluss::make_series({1.0, 2.0}));
  auto small_other = Shelf(pluss::make_series({3.0, 4.0}));
  Shelf bad;
  try {
    auto out2 = bad.corr_with(small_other, ShelfCorrMethod::Pearson, 5);
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_with: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::corr`](corr.md): the same computation, returned as a raw `double`
  with `NaN` on failure instead of a validity-gated `ShelfValue`.
- [`Shelf::covar`](covar.md): the unnormalized counterpart.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="corr.html">
    <span class="label">Previous</span>
    <span class="title">corr</span>
  </a>
  <a class="next-link" href="count.html">
    <span class="label">Next</span>
    <span class="title">count</span>
  </a>
</div>

