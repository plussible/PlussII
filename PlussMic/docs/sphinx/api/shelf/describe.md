<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ee875a1ebd5c -->

# Shelf::describe

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
ShelfView Shelf::describe(bool render = false) const
```

## What It Does

Returns a compact statistical summary of one shelf, as a `ShelfView` whose case
labels are the names of the computed statistics. The exact statistics depend on
the payload kind:

- **Numeric `Series`**: the same eight statistics, in the same order, as
  [`DataFrame::describe()`](../dataframe/describe.md) computes per column —
  `count`, `mean`, `std` (sample standard deviation, `n - 1` denominator), `min`,
  `25%`, `50%`, `75%` (quantiles via linear interpolation between ranks), `max`.
  Internally this wraps the shelf in a one-column `DataFrame`, calls its
  `describe()`, and extracts the single resulting column back out — so it's the
  exact per-column counterpart of that method, not a separately implemented
  calculation.
- **`Note`-kind**: a frequency-oriented summary instead — `count` (non-missing
  entries), `unique` (distinct non-missing values), `top` (the most frequent
  value, ties kept in first-occurrence order via [`freq()`](freq.md), not
  alphabetical order), `freq` (that value's count).
- **Anything else** (`Timeline`, `TimeIndex`, non-numeric `Series`): throws —
  `describe()` has no defined summary for those payload kinds.

- Numeric statistics match [`DataFrame::describe()`](../dataframe/describe.md)
  exactly — `std` uses `n - 1` (sample standard deviation), and quartiles use
  linear interpolation between the two closest ranks, so `50%` coincides with the
  median exactly, including for even-sized samples.
- For `Note`-kind shelves, `top` comes from [`freq()`](freq.md); ties for
  `top` keep first-occurrence order, not alphabetical order.
- The returned view always has a display name (`"value"` if the source shelf
  didn't already have one), so the render footer reads `Name: ..., ptype: ...`.
- Restricted to numeric `Series` and `Note` payloads; `Timeline`, `TimeIndex`, and
  non-numeric `Series` all throw `"Shelf::describe supports numeric Series and
  Note payloads"`.

## Parameters

**render** (`bool`, default `false`)

See [`head()`](head.md)'s parameter description — auto-render-on-scope-exit
only; has no effect on what an explicit `std::cout << ...` prints.

## Returns

`ShelfView`
    A summary view with one entry per statistic, labeled by statistic name. It is
    given a display name — the source shelf's own [`name()`](name.md)
    if it has one, or `"value"` otherwise — so the render footer always reads
    `Name: {name}, ptype: {kind}` rather than the plain `ptype: {kind}` a default
    shelf shows.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Describe a numeric shelf.

<!-- example: table/reference/shelf/describe_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out = scores.describe(false);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
count  4
 mean  25
  std  12.90994449
  min  10
  25%  17.5
  50%  25
  75%  32.5
  max  40
Name: value, ptype: Series
```
<!-- /example -->

### Example 2

Missing values are excluded from every statistic, the same per-column skip [`DataFrame::describe()`](../dataframe/describe.md) uses.

<!-- example: table/reference/shelf/describe_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(pluss::make_series({10.0, 20.0, 0.0, 40.0}), pluss::make_series(std::vector<bool>{true, true, false, true}));
  auto out2 = with_gap.describe(false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
count  3
 mean  23.33333333
  std  15.27525232
  min  10
  25%  15
  50%  20
  75%  30
  max  40
Name: value, ptype: Series
```
<!-- /example -->

### Example 3

Describe a `Note`-kind shelf — a frequency summary instead of numeric statistics.

<!-- example: table/reference/shelf/describe_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  auto out3 = cities.describe(false);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
 count  5
unique  3
   top  Accra
  freq  2
Name: value, ptype: Note
```
<!-- /example -->

### Example 4

Any other payload kind throws.

<!-- example: table/reference/shelf/describe_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto events = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}));
  try {
    auto bad = events.describe();
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::describe supports numeric Series and Note payloads
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/describe_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Kumasi", "Tema"}));
  Shelf bad;
  try {
    auto out3 = bad.describe(false);
  } catch (const pluss::Error& e) {
    std::cout << "describe: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
describe: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::describe`](../dataframe/describe.md): the same summary computed
  for every numeric feature of a frame at once.
- [`Shelf::freq`](freq.md): the full frequency table this method's `Note`-kind
  `top`/`freq` are drawn from.
- [`Shelf::mean`](mean.md), [`Shelf::std`](std.md),
  [`Shelf::percentiles`](percentiles.md): compute one specific numeric statistic
  directly instead of the full summary.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="distinct.html">
    <span class="label">Next</span>
    <span class="title">distinct</span>
  </a>
</div>

