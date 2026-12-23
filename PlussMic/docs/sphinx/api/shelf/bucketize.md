<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5f6acfa5e354 -->

# Shelf::bucketize

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::bucketize(pluss::RangeView<double> bins, pluss::RangeView<std::int64_t> labels = {}, bool right = true, bool include_lowest = true) const
```

## What It Does

Converts a numeric shelf into interval labels defined by explicit bin edges —
the one-dimensional building block behind histogram-style feature engineering,
grading bands, and coarse segmentation. `bins` must be strictly increasing and
supply `N + 1` edges to define `N` buckets; each value is assigned the index
(or explicit label) of the bucket whose interval contains it. A value falling
outside every bucket's interval (below the first edge, or above the last, given
the `right`/`include_lowest` closure rules) becomes missing in the result,
rather than clamping into the nearest bucket or throwing.

`right` controls interval closure: `right = true` (the default) makes each
interval `(edge[i], edge[i+1]]` — closed on the right, open on the left — while
`right = false` makes it `[edge[i], edge[i+1])`. `include_lowest` (only
relevant when `right = true`) additionally admits the exact lower bound of the
*first* interval, so it behaves as `[edge[0], edge[1]]` instead of `(edge[0],
edge[1]]` for that one interval only.

- `N + 1` bin edges are required to produce `N` buckets.
- Bin edges must be strictly increasing and non-`NaN`, or it throws
  `"Shelf::bucketize: bin edges must be strictly increasing"` /
  `"Shelf::bucketize: bin edges must not be NaN"`.
- A value outside every interval becomes missing in the result — it is never
  clamped into the nearest bucket.
- Restricted to numeric `Series` payloads; any other kind throws
  `"Shelf::bucketize is only valid for numeric Series payload"`.
- Explicit `labels`, when given, must have exactly `bins.size() - 1` entries,
  or it throws `"Shelf::bucketize: labels size must equal bins.size() - 1"`.

## Parameters

**bins** (`pluss::RangeView<double>`)

Strictly increasing interval edges — `N + 1` edges define `N` buckets. Must
contain at least two edges, none of them `NaN`, or it throws.

**labels** (`pluss::RangeView<std::int64_t>`, optional)

Explicit bucket labels, one per bucket. Left empty (the default) to use
`0, 1, 2, ...` as labels. If given, its length must equal `bins.size() - 1`,
or it throws.

**right** (`bool`, default `true`)

`true`: each interval is right-closed, left-open (`(a, b]`). `false`:
left-closed, right-open (`[a, b)`).

**include_lowest** (`bool`, default `true`)

When `right = true`, additionally admits the exact lower bound of the
*first* interval only. Has no additional effect when `right = false`,
since the first interval is already left-closed in that case.

## Returns

`Shelf`
    A numeric shelf of bucket labels, the same length as the source, with a
    missing entry wherever the source value falls outside every bucket's
    interval.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Bucketize with default (`0, 1, 2, ...`) output labels.

<!-- example: table/reference/shelf/bucketize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out = scores.bucketize({0.0, 20.0, 40.0, 60.0});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  0
1  0
2  1
3  1
4  2
ptype: Series
```
<!-- /example -->

### Example 2

Bucketize with explicit output labels.

<!-- example: table/reference/shelf/bucketize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}));
  auto out2 = scores.bucketize({0.0, 20.0, 40.0, 60.0}, {10, 20, 30}, true, true);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  10
2  20
3  20
4  30
ptype: Series
```
<!-- /example -->

### Example 3

A value outside every bucket's interval becomes missing.

<!-- example: table/reference/shelf/bucketize_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_outlier = Shelf(pluss::make_series({-5.0, 10.0, 70.0}));
  auto out3 = with_outlier.bucketize({0.0, 20.0, 40.0, 60.0});
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  0
2  NULL
ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/bucketize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_outlier = Shelf(pluss::make_series({-5.0, 10.0, 70.0}));
  Shelf bad;
  try {
    auto out3 = bad.bucketize({0.0, 20.0, 40.0, 60.0});
  } catch (const pluss::Error& e) {
    std::cout << "bucketize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
bucketize: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::bucketize`](../dataframe/bucketize.md): bucketize selected
  numeric frame features while preserving the rest of the table.
- [`Shelf::between`](between.md): test interval membership directly, without
  collapsing values into bucket labels.
- [`Shelf::clip`](clip.md): constrain values into a range instead of
  labeling which sub-interval they fall in.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="bounded.html">
    <span class="label">Previous</span>
    <span class="title">bounded</span>
  </a>
  <a class="next-link" href="casefold.html">
    <span class="label">Next</span>
    <span class="title">casefold</span>
  </a>
</div>

