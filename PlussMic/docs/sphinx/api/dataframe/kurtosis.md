<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 975ba5319685 -->

# DataFrame::kurtosis

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::kurtosis(Axis axis = Axis::Case, std::int64_t min_count = 4) const
```

## What It Does

Reduces every numeric feature to its (bias-adjusted) sample **excess** kurtosis — a
measure of how heavy a distribution's tails are relative to a normal distribution —
returning one `Shelf` whose entries line up with the frame's numeric feature names,
the same shape [`skew()`](skew.md) returns. Because this is *excess* kurtosis (not raw
kurtosis), a normal distribution scores `0`: a positive value describes heavier tails
and a sharper peak than normal, a negative value describes lighter tails and a flatter
peak. Non-numeric features are skipped entirely.

As with `skew()`, nulls are always excluded from the moment computation — there is no
`skipnull` parameter — and there is a hard statistical floor instead: a feature needs
at least **four** observed values before excess kurtosis is even defined (the fourth
moment's bias correction divides by `(n - 2)(n - 3)`, which is undefined below that).
`min_count` can raise that floor further but never lower it below `4`.

- `kurtosis()`'s result is labeled by feature name and prints like a small labeled
  `Series`, not like a row sliced from the source frame.
- Non-numeric features never appear in the result; they are neither computed as an
  error nor silently coerced.
- A feature whose values have zero variance reports a kurtosis of exactly `0` rather
  than an undefined `0/0`, the same zero-variance short-circuit `skew()` applies.
- This is **excess** kurtosis (normal distribution scores `0`), not raw kurtosis
  (normal distribution scores `3`) — the `-3.0` term baked into the formula is what
  makes it "excess."

## Parameters

**axis** (`Axis`, default `Axis::Case`)

Reduction direction. `Axis::Case` (the default) reduces down each feature's cases,
producing one kurtosis value per feature. `Axis::Feature` reduces across each row's
features instead, producing one value per case.

**min_count** (`std::int64_t`, default `4`)

The minimum number of non-null observations a feature must have before it is assigned
a real kurtosis value at all. Passing a value below `4` has no effect — the method
always enforces `max(4, min_count)` — but passing a larger value raises the bar.

## Returns

`Shelf`
    One entry per participating numeric feature, labeled by feature name, holding that
    feature's sample excess kurtosis.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Compute the excess kurtosis of every numeric feature, the default `min_count`.

<!-- example: table/reference/dataframe/kurtosis_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });

  auto kurt = orders.kurtosis();
  std::cout << kurt; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  -1.2
     units  -0.8591715976
unit_price  -3.146074484
  discount  -1.988919668
ptype: Series
```
<!-- /example -->

### Example 2

Raise `min_count` above the statistical floor to require every case be present.

<!-- example: table/reference/dataframe/kurtosis_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto kurt_strict = orders.kurtosis(Axis::Case, 6);
  std::cout << kurt_strict; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  -1.2
     units  -0.8591715976
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 3

See the hard floor in effect: a three-case frame can never produce a kurtosis, no matter what `min_count` is passed.

<!-- example: table/reference/dataframe/kurtosis_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  auto kurt_too_small = orders.head(3).kurtosis();
  std::cout << kurt_too_small; std::cout << "\n";
  return 0;
}
```

Output

```text
  order_id  NULL
     units  NULL
unit_price  NULL
  discount  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/kurtosis_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"order_id",   Shelf(pluss::make_series({101, 102, 103, 104, 105, 106}))},
      {"units",      Shelf(pluss::make_series({2, 5, 1, 3, 4, 2}))},
      {"unit_price", Shelf(pluss::make_series({1200.0, 45.5, 1150.0, 320.0, 42.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, true, true, true, false}))},
      {"discount",   Shelf(pluss::make_series({0.1, 0.05, 0.0, 0.08, 0.05, 0.12}), pluss::make_series(std::vector<bool>{true, true, false, true, true, true}))},
  });
  DataFrame bad;
  try {
    auto kurt_strict = bad.kurtosis(Axis::Case, 6);
  } catch (const pluss::Error& e) {
    std::cout << "kurtosis: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kurtosis: DataFrame: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::skew`](skew.md): the asymmetry counterpart to this measure of tail
  weight, sharing the same `axis` / `min_count` shape (with a floor of `3` instead of
  `4`).
- [`DataFrame::std`](std.md), [`DataFrame::var`](var.md): the second-moment statistics
  this method's fourth moment builds on.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="kindelize.html">
    <span class="label">Previous</span>
    <span class="title">kindelize</span>
  </a>
  <a class="next-link" href="labels.html">
    <span class="label">Next</span>
    <span class="title">labels</span>
  </a>
</div>

