<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ecbac9a77d5b -->

# DataFrame::corr_with

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Shelf DataFrame::corr_with(const DataFrame& other, CorrMethod method = CorrMethod::Pearson, std::int64_t min_count = 1) const
DataFrame DataFrame::corr_with(pluss::RangeView<DataFrame> others, CorrMethod method = CorrMethod::Pearson, std::int64_t min_count = 1) const
```

## What It Does

Correlates this frame against one or more *peer* frames, feature-by-feature under the
*same* name — the cross-frame counterpart to [`corr()`](corr.md)'s within-frame,
feature-against-feature matrix. For each feature name shared by both frames (matched
by name, restricted to numeric `Series` features on both sides), `corr_with()`
computes a single correlation value between this frame's column and `other`'s
same-named column, treating each row (matched by case label, restricted to labels
present on both sides) as one paired observation. The result is a compact, one-value-
per-shared-feature summary — not a full N×N matrix, since there's exactly one
sensible comparison per shared name.

The single-frame overload returns a `Shelf` whose case labels *are* the shared
feature names; the multi-frame overload runs the same computation once per peer frame
and lays the results side by side as columns named `frame_0`, `frame_1`, ... in the
order `others` was given.

- Only features present, by name, on *both* frames participate; a feature unique to
  either side is silently skipped, never padded with `NULL`.
- Rows are matched by case-label value before the statistic is computed — this is a
  case-aware comparison, not a blind positional zip of the two columns.
- The multi-peer overload's output columns are always named positionally
  (`frame_0`, `frame_1`, ...); there is no way to have it adopt a peer frame's
  `title()` or some other identifying name automatically.

## Parameters

**other** (`const DataFrame&`, single-peer overload)

The one frame to correlate against, feature-by-feature under matching names.

**others** (`pluss::RangeView<DataFrame>`, multi-peer overload)

Several frames to correlate against in one call; each becomes one output column,
named positionally (`frame_0`, `frame_1`, ...) rather than by any property of the
peer frame itself. Throws `"DataFrame::corr_with: expected at least one comparison
frame"` if empty.

**method** (`CorrMethod`, default `Pearson`)

`Pearson`, `Spearman`, or `KendallTau` — the same three correlation statistics
[`corr()`](corr.md) supports, with the same tradeoffs described there.

**min_count** (`std::int64_t`, default `1`)

Minimum number of paired, non-null observations required for a feature's correlation
to be computed at all; must be `>= 1`.

## Returns

`Shelf`
    (single-peer overload) One value per feature name shared by both frames, case-
    labeled by feature name. Throws `"DataFrame::corr_with: no common numeric
    features"` if this frame and `other` share no numeric feature name at all.

`DataFrame`
    (multi-peer overload) One column per peer frame (`frame_0`, `frame_1`, ...), each
    holding the same per-feature correlation values as the single-peer overload would
    for that one comparison — including the same `"no common numeric features"` throw,
    per peer frame, since each column is computed via one single-peer call.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Correlate against one peer frame, feature-by-feature.

<!-- example: table/reference/dataframe/corr_with_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });

  auto other_run = DataFrame({
      {"x", Shelf(pluss::make_series({2.0, 4.0, 5.0, 8.0}))},
      {"y", Shelf(pluss::make_series({1.0, 3.0, 2.0, 4.0}))},
  });

  auto out = this_run.corr_with(other_run);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
x  0.981155781
y  0.8
ptype: Series
```
<!-- /example -->

### Example 2

Correlate against two peer frames at once, one of which is a perfect mirror-image (and therefore perfectly *anti*-correlated).

<!-- example: table/reference/dataframe/corr_with_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  auto other_run = DataFrame({
      {"x", Shelf(pluss::make_series({2.0, 4.0, 5.0, 8.0}))},
      {"y", Shelf(pluss::make_series({1.0, 3.0, 2.0, 4.0}))},
  });
  auto mirrored_run = DataFrame({
      {"x", Shelf(pluss::make_series({4.0, 3.0, 2.0, 1.0}))},
      {"y", Shelf(pluss::make_series({8.0, 6.0, 4.0, 2.0}))},
  });

  std::array<DataFrame, 2> peers{other_run, mirrored_run};
  auto out = this_run.corr_with(peers);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
===========================
     | frame_0      frame_1
---------------------------
0    | 0.981155781  -1     
1    | 0.8          -1     
---------------------------
[2 cs x 2 feat]
```
<!-- /example -->

### Example 3

Pass `method` explicitly, and see `Pearson` and `Spearman` disagree on a relationship that is monotonic but not linear.

<!-- example: table/reference/dataframe/corr_with_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto this_mono = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  auto other_mono = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 4.0, 9.0, 16.0}))},
  });

  auto pearson_out = this_mono.corr_with(other_mono, DataFrame::CorrMethod::Pearson);
  std::cout << pearson_out; std::cout << "\n";

  auto spearman_out = this_mono.corr_with(other_mono, DataFrame::CorrMethod::Spearman);
  std::cout << spearman_out; std::cout << "\n";
  return 0;
}
```

Output

```text
x  0.9843740387
ptype: Series

x  1
ptype: Series
```
<!-- /example -->

### Example 4

Two throws: no shared numeric feature name between the frames (single-peer overload), and an empty peer list (multi-peer overload).

<!-- example: table/reference/dataframe/corr_with_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  auto disjoint = DataFrame({
      {"z", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });

  try {
    auto out = this_run.corr_with(disjoint);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }

  try {
    std::array<DataFrame, 0> empty_peers{};
    auto out = this_run.corr_with(empty_peers);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
DataFrame::corr_with: no common numeric features
DataFrame::corr_with: expected at least one comparison frame
```
<!-- /example -->

### Example 5

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/corr_with_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto this_run = DataFrame({
      {"x", Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"y", Shelf(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });

  auto other_run = DataFrame({
      {"x", Shelf(pluss::make_series({2.0, 4.0, 5.0, 8.0}))},
      {"y", Shelf(pluss::make_series({1.0, 3.0, 2.0, 4.0}))},
  });
  DataFrame bad;
  try {
    auto out = bad.corr_with(other_run);
  } catch (const pluss::Error& e) {
    std::cout << "corr_with: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
corr_with: DataFrame::match: left frame is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`DataFrame::corr`](corr.md): the within-frame correlation matrix this method's
  single-peer computation is built from.
- [`DataFrame::covar`](covar.md): the covariance-scale analogue of `corr()`.
- [`DataFrame::combine`](combine.md): merge two frames' features together directly,
  rather than only comparing them statistically.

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

