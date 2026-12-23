<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c8fa7eece160 -->

# Shelf::rank

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::rank(RankTieRule ties = RankTieRule::Average, RankNullRule nulls = RankNullRule::Keep, bool ascending = true, bool percentage = false) const
```

## What It Does

Assigns a numeric rank (`1` = smallest, by default) to every entry, based on
its value relative to the rest of the shelf. Ties — entries with equal
value — are resolved by `ties`, and missing entries are handled by `nulls`.
Always returns a `Float64` (or `Float32` off-CPU) shelf the same length as the
source, regardless of the source's own dtype, since `Average` and `percentage`
ranks are inherently fractional. Restricted to numeric `Series` payloads; every
other kind or dtype throws.

`ties` controls what rank a group of equal values receives:

- **`Average`** (the default): every tied entry gets the mean of the rank
  positions the group spans (e.g. a 2-way tie for ranks `3`–`4` gives both
  entries `3.5`).
- **`Lowest`**: every tied entry gets the group's lowest rank position.
- **`Highest`**: every tied entry gets the group's highest rank position.
- **`First`**: ties are broken by original order — the earlier-occurring entry
  gets the lower rank number, so no two entries ever tie.
- **`Dense`**: like `Lowest`, but the next distinct value's rank always follows
  immediately after (no rank numbers are skipped for the size of a tie group).

`nulls` controls what happens to missing entries:

- **`Keep`** (the default): missing entries are excluded from ranking
  entirely, and their own output position is missing too.
- **`Top`**: missing entries participate in ranking and are treated as the
  smallest (or largest, if `ascending = false`) possible value, so they receive
  the lowest ranks. Every position gets a real (non-missing) rank.
- **`Bottom`**: the mirror of `Top` — missing entries rank last. Every
  position gets a real rank.

- Always returns `Float64`/`Float32`, regardless of the source dtype — `1.0`
  through `size()` (or a fraction of that range with `percentage = true`), not
  necessarily whole numbers once `ties = Average` or `percentage = true` is in
  play.
- `nulls = Keep` is the only mode where the output can itself contain missing
  entries; `Top` and `Bottom` always produce a fully-valid rank shelf.
- Restricted to numeric `Series` payloads; anything else throws
  `"Shelf::rank: expected a real numeric Series Shelf"`.

## Parameters

**ties** (`RankTieRule`, default `Average`)

How equal-valued entries share rank numbers: `Average`, `Lowest`,
`Highest`, `First`, or `Dense`.

**nulls** (`RankNullRule`, default `Keep`)

How missing entries are handled: `Keep` (exclude, stays missing), `Top`
(ranks first), or `Bottom` (ranks last).

**ascending** (`bool`, default `true`)

`true` ranks the smallest value `1`; `false` reverses it so the largest
value is `1`.

**percentage** (`bool`, default `false`)

When `true`, divides every rank by the number of ranked entries, producing
a fraction in `(0, 1]` instead of a raw rank number.

## Returns

`Shelf`
    A `Float64` (or `Float32` off-CPU) shelf of ranks, the same length as the
    source.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default ranking — smallest value gets rank `1`, ties average their rank positions.

<!-- example: table/reference/shelf/rank_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  auto out = scores.rank();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1.5
1  1.5
2  3.5
3  3.5
ptype: Series
```
<!-- /example -->

### Example 2

`ties = RankTieRule::First` breaks ties by original order instead of averaging — no two entries ever tie.

<!-- example: table/reference/shelf/rank_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  auto out2 = scores.rank(RankTieRule::First);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  2
2  3
3  4
ptype: Series
```
<!-- /example -->

### Example 3

`ties = RankTieRule::Dense` doesn't skip rank numbers for the size of a tie group.

<!-- example: table/reference/shelf/rank_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  auto out3 = scores.rank(RankTieRule::Dense);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  1
2  2
3  2
ptype: Series
```
<!-- /example -->

### Example 4

`nulls = RankNullRule::Keep` (the default) excludes missing entries from ranking — they stay missing in the output too.

<!-- example: table/reference/shelf/rank_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out4 = with_gap.rank();
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  1
1  NULL
2  2
ptype: Series
```
<!-- /example -->

### Example 5

`nulls = RankNullRule::Top` gives the missing entry a real rank — the lowest one, since it's treated as smaller than every observed value.

<!-- example: table/reference/shelf/rank_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_series({10.0, 20.0, 30.0}),
      pluss::make_series(std::vector<bool>{true, false, true})
  );
  auto out5 = with_gap.rank(RankTieRule::Average, RankNullRule::Top);
  std::cout << out5; std::cout << "\n";
  return 0;
}
```

Output

```text
0  2
1  1
2  3
ptype: Series
```
<!-- /example -->

### Example 6

`percentage = true` divides every rank by the total ranked count.

<!-- example: table/reference/shelf/rank_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto clean = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto out6 = clean.rank(RankTieRule::Average, RankNullRule::Keep, true, true);
  std::cout << out6; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0.25
1  0.5
2  0.75
3  1
ptype: Series
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/rank_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 10.0, 20.0, 20.0}));
  Shelf bad;
  try {
    auto out2 = bad.rank(RankTieRule::First);
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rank: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::arrange`](arrange.md): reorder by value directly, rather
  than assigning a rank number in place.
- [`Shelf::percentiles`](percentiles.md): the value at a given fractional
  position, the inverse question to ranking.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rand.html">
    <span class="label">Previous</span>
    <span class="title">rand</span>
  </a>
  <a class="next-link" href="rdiv.html">
    <span class="label">Next</span>
    <span class="title">rdiv</span>
  </a>
</div>

