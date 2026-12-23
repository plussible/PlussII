<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c02906d3915c -->

# Shelf::percentiles

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::percentiles(pluss::RangeView<double> points = {0.25, 0.5, 0.75}, std::int64_t min_count = 1) const
```

## What It Does

Computes the value at each requested fractional position (`0.0` = minimum,
`1.0` = maximum, `0.5` = median) among the shelf's observed values, using the
same linear-interpolation-between-ranks convention as
[`describe()`'s](describe.md) `25%`/`50%`/`75%` rows and
[`median()`](median.md). Missing entries are dropped first (via
[`dropnull()`](dropnull.md)). Returns a new shelf — one entry per requested
point, in the order given — rather than a scalar `ShelfValue`, so the
`0.5` point (for example) computes exactly the same value
[`median()`](median.md) would.

If there are no observed values at all (or fewer than `min_count`), every
requested point comes back **missing** rather than throwing — the underlying
storage is `0`, but it's marked invalid, so it renders and inspects as `NULL`
like any other missing entry.

- The `0.5` point always matches [`median()`](median.md) exactly, and every
  point matches the corresponding quartile row in
  [`describe()`](describe.md) when it happens to request `0.25`/`0.5`/`0.75`.
- No observed values (or a count below `min_count`) produces a fully-missing
  result, not a thrown error.
- `points` must be non-empty and every value in `[0, 1]`, or it throws.
- Restricted to numeric `Series` payloads; anything else throws
  `"Shelf::percentiles: expected a real numeric Series Shelf"`.

## Parameters

**points** (`pluss::RangeView<double>`, default `{0.25, 0.5, 0.75}`)

The fractional positions to evaluate, each in `[0, 1]`. Must be
non-empty, or it throws.

**min_count** (`std::int64_t`, default `1`)

The smallest number of observed values still considered valid. Below it,
every requested point comes back missing rather than throwing.

## Returns

`Shelf`
    A new shelf, one entry per requested point (in the order given), holding
    the interpolated value at each fractional position.

## Errors

Raises `pluss::Error` when an argument is outside its allowed range; or when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default quartiles.

<!-- example: table/reference/shelf/percentiles_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.percentiles();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  17.5
1  25
2  32.5
ptype: Series
```
<!-- /example -->

### Example 2

Custom points — the minimum and maximum, as `0.0` and `1.0`.

<!-- example: table/reference/shelf/percentiles_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out2 = scores.percentiles({0.0, 1.0});
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  40
ptype: Series
```
<!-- /example -->

### Example 3

Missing entries are excluded before computing.

<!-- example: table/reference/shelf/percentiles_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 100.0, 20.0, 30.0, 40.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true, true})
  );
  auto out3 = with_gap.percentiles();
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  17.5
1  25
2  32.5
ptype: Series
```
<!-- /example -->

### Example 4

No observed values (or fewer than `min_count`) — every point comes back missing, rather than throwing.

<!-- example: table/reference/shelf/percentiles_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto all_missing = Shelf(
      pluss::make_series({1.0, 2.0}),
      pluss::make_series(std::vector<bool>{false, false})
  );
  auto out4 = all_missing.percentiles();
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  NULL
2  NULL
ptype: Series
```
<!-- /example -->

### Example 5

A point outside `[0, 1]` throws.

<!-- example: table/reference/shelf/percentiles_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  try {
    auto bad = scores.percentiles({0.5, 1.5});
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::percentiles: points must be in [0, 1]
```
<!-- /example -->

### Example 6

An error: an argument outside its allowed range.

<!-- example: table/reference/shelf/percentiles_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto s = Shelf(pluss::make_series({1.0, 2.0, 3.0}));
  auto t = Shelf(pluss::make_note({"Accra", "Tema", "Kumasi"}));
  try {
    auto r = s.percentiles({2.0});
    std::cout << "percentiles: no error\n";
  } catch (const pluss::Error& err) {
    std::cout << err.message() << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::percentiles: points must be in [0, 1]
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/percentiles_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  Shelf bad;
  try {
    auto out2 = bad.percentiles({0.0, 1.0});
  } catch (const pluss::Error& e) {
    std::cout << "percentiles: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
percentiles: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::median`](median.md): the special case of this method at the `0.5`
  point.
- [`Shelf::describe`](describe.md): a wider numeric summary that includes the
  default quartiles.
- [`Shelf::rank`](rank.md): assigns a rank to each entry, the inverse
  question to evaluating a percentile.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="partition.html">
    <span class="label">Previous</span>
    <span class="title">partition</span>
  </a>
  <a class="next-link" href="plot.html">
    <span class="label">Next</span>
    <span class="title">plot</span>
  </a>
</div>

