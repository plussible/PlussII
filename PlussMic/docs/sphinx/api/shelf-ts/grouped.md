<!-- pluss-hand-authored -->

# TimeSeriesAccessor::grouped

[Back to TimeSeriesAccessor API Reference](../../shelf_ts_accessor_api_reference)

## Signature

```cpp
Shelf TimeSeriesAccessor::grouped(const Shelf& groups, std::int64_t window, WindowStatistic statistic = WindowStatistic::Mean, const WindowOptions& options = {}) const
```

## What It Does

Computes the same fixed-row-count rolling window [`rolling()`](rolling.md)
does, but **restarted independently within each group** — positions are
partitioned by `groups` (compared by value, any shelf kind), and within each
group the rolling window only ever sees that group's own positions, in their
original relative order, never crossing a group boundary.

Every position whose `groups` entry is **missing** is treated as belonging to
one single, shared "ungrouped" bucket — not its own separate group, and not
excluded from the result. That bucket's positions are windowed together, in
their original relative order, even though they may be far apart (and separated
by other groups' positions) in the source shelf. See Example 2.

- Groups are compared by value (via each group's own display/string form), not
  identity — any shelf kind works as `groups`.
- Every position with a missing `groups` entry shares one common bucket,
  windowed together in original relative order — it is not excluded from the
  result, and it is not treated as its own separate group per distinct missing
  cause. See Example 2.
- `groups` must be the same length as the bound shelf, or it throws
  `"Shelf::grouped: group length mismatch"`.
- A pre-existing missing entry in the *values* shelf (as opposed to `groups`)
  is skipped within any window that contains it, the same as
  [`rolling()`](rolling.md).
- Restricted to numeric `Series` payloads for the values shelf; anything else
  throws `"Shelf::grouped: expected a real numeric Series Shelf"`.

## Parameters

**groups** (`const Shelf&`)

The grouping key, one entry per position, same length as the bound shelf.
Any shelf kind; compared by value.

**window** (`std::int64_t`)

The trailing window size, in positions, applied independently within each
group.

**statistic** (`WindowStatistic`, default `Mean`)

The statistic computed over each window — same set `rolling()` supports.

**options** (`const WindowOptions&`)

Same meaning as [`rolling()`](rolling.md)'s fixed-window overload
(`min_count`, `ddof`, `centered`, `closure`).

## Returns

`Shelf`
    A new shelf, same length as the bound source, holding the per-group
    rolling statistic at each position.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Two groups, each windowed independently — the window restarts at each group's own first position, not the shelf's.

<!-- example: table/reference/shelf_ts/grouped_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}));
  auto groups = Shelf(pluss::make_note({"A", "A", "B", "B", "A", "B"}));

  auto out = values.ts().grouped(groups, 2);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  15
2  30
3  35
4  35
5  50
ptype: Series
```
<!-- /example -->

### Example 2

Positions with a missing group key share one common "ungrouped" bucket, windowed together in their original relative order even when other groups' positions sit between them.

<!-- example: table/reference/shelf_ts/grouped_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values2 = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0}));
  auto groups2 = Shelf(
      pluss::make_note({"A", "x", "B", "y"}),
      pluss::make_series(std::vector<bool>{true, false, true, false})
  );

  auto out2 = values2.ts().grouped(groups2, 2);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  30
ptype: Series
```
<!-- /example -->

### Example 3

Mismatched `groups` length throws.

<!-- example: table/reference/shelf_ts/grouped_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}));
  auto short_groups = Shelf(pluss::make_note({"A", "B"}));
  try {
    auto bad = values.ts().grouped(short_groups, 2);
  } catch (const pluss::Error& e) {
    std::cout << e.message();
  }
  return 0;
}
```

Output

```text
Shelf::grouped: group length mismatch
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_ts/grouped_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto values = Shelf(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0, 60.0}));
  auto groups = Shelf(pluss::make_note({"A", "A", "B", "B", "A", "B"}));
  Shelf bad;
  try {
    auto out = bad.ts().grouped(groups, 2);
  } catch (const pluss::Error& e) {
    std::cout << "grouped: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
grouped: TimeSeriesAccessor::grouped: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`TimeSeriesAccessor::rolling`](rolling.md): the same fixed-window engine,
  applied to the whole shelf instead of independently per group.
- [`TimeSeriesAccessor::expanding`](expanding.md): a growing (not fixed-width)
  window, applied to the whole shelf.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ge.html">
    <span class="label">Previous</span>
    <span class="title">ge</span>
  </a>
  <a class="next-link" href="gt.html">
    <span class="label">Next</span>
    <span class="title">gt</span>
  </a>
</div>

