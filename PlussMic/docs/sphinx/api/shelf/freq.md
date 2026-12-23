<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f9805bd28807 -->

# Shelf::freq

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::freq() const
Shelf Shelf::freq(ShelfFreqOptions options) const
```

## What It Does

Counts how often each distinct value occurs in the shelf, and returns the
counts as a new `Shelf` whose case labels are the distinct source values —
the 1D value-count surface. Counts are sorted by frequency descending by
default; ties keep the values' original **first-occurrence** relative order
(a stable sort), not alphabetical order.

Use [`DataFrame::freq`](../dataframe/freq.md) for grouped frequencies across
one or more `DataFrame` features instead of a single shelf.

- The default sort is stable: values tied at the same count keep their
  original first-occurrence relative order. This is different from
  [`DataFrame::tally`](../dataframe/tally.md), which breaks ties
  alphabetically by key.
- `top` truncates *after* sorting (when `sort = true`), so it keeps the
  highest-count rows, never an arbitrary prefix of the unsorted data.
- A negative `top` throws.
- [`Shelf::describe()`](describe.md) uses `freq()` internally to compute a
  `Note`-kind shelf's `top`/`freq` summary fields, and inherits this same
  tie-break behavior.

## Parameters

**options** (`ShelfFreqOptions`, optional)

### `ShelfFreqOptions` fields

| Field | Type | Default |
|---|---|---|
| `kind` | `ShelfFreqKind` | `ShelfFreqKind::Count` |
| `dropnull` | `bool` | `true` |
| `sort` | `bool` | `true` |
| `ascending` | `bool` | `false` |
| `top` | `std::int64_t` | `0` |

**options.kind** (`ShelfFreqKind`, default `Count`)

`Count` returns raw occurrence counts (`Int64`). `Prop` returns each value's
count divided by the total number of counted rows (`Float64`).

**options.dropnull** (`bool`, default `true`)

When `true`, a missing (invalid) row is excluded entirely before counting.
When `false`, missing rows are tallied together under the label `"NULL"`.

**options.sort** (`bool`, default `true`)

When `true`, results are ordered by count, descending unless `ascending` is
set. When `false`, results stay in first-occurrence order and `ascending` has
no effect.

**options.ascending** (`bool`, default `false`)

Only applies when `sort = true`. `true` sorts smallest-count-first instead of
the default largest-first.

**options.top** (`std::int64_t`, default `0`)

Keeps only the first `top` rows after ordering. `0` keeps every distinct
value. Must be `>= 0` — a negative `top` throws `"Shelf::freq: top must be
>= 0"`.

## Returns

`Shelf`
    A numeric shelf — `Int64` when `kind = Count`, `Float64` when
    `kind = Prop` — with the distinct source values as its case labels, named
    `"count"` or `"prop"` to match `kind`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Default counts, sorted descending, for a `Note`-kind shelf with a repeated value.

<!-- example: table/reference/shelf/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}));
  auto counts = cities.freq();
  std::cout << counts; std::cout << "\n";
  return 0;
}
```

Output

```text
Accra  3
 Tema  2
Name: count, ptype: Series
```
<!-- /example -->

### Example 2

`ShelfFreqKind::Prop` returns proportions instead of raw counts.

<!-- example: table/reference/shelf/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto cities = Shelf(pluss::make_note({"Accra", "Tema", "Accra", "Tema", "Accra"}));
  auto prop = cities.freq({.kind = ShelfFreqKind::Prop});
  std::cout << prop; std::cout << "\n";
  return 0;
}
```

Output

```text
Accra  0.6
 Tema  0.4
Name: prop, ptype: Series
```
<!-- /example -->

### Example 3

Keep missing values in the tally (under `"NULL"`) and skip sorting, so the result stays in first-occurrence order.

<!-- example: table/reference/shelf/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(
      pluss::make_note({"Accra", "x", "Tema"}),
      pluss::make_series(std::vector<bool>{true, false, true}));

  auto out = with_gap.freq({.dropnull = false, .sort = false});
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
Accra  1
 NULL  1
 Tema  1
Name: count, ptype: Series
```
<!-- /example -->

### Example 4

A genuine tie, to show the tie-break is first-occurrence order, not alphabetical.

<!-- example: table/reference/shelf/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = Shelf(pluss::make_note({"east", "west", "east", "north"}));
  auto tied = regions.freq();
  std::cout << tied; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  2
 west  1
north  1
Name: count, ptype: Series
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/freq_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto regions = Shelf(pluss::make_note({"east", "west", "east", "north"}));
  Shelf bad;
  try {
    auto tied = bad.freq();
  } catch (const pluss::Error& e) {
    std::cout << "freq: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
freq: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`DataFrame::freq`](../dataframe/freq.md): the grouped, multi-feature
  counterpart.
- [`Shelf::distinct`](distinct.md): the same set of unique values, without
  counts, in first-occurrence order.
- [`Shelf::describe`](describe.md): a fuller summary that uses `freq()`
  internally for `Note`-kind shelves.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="framerize.html">
    <span class="label">Previous</span>
    <span class="title">framerize</span>
  </a>
  <a class="next-link" href="fullmatch.html">
    <span class="label">Next</span>
    <span class="title">fullmatch</span>
  </a>
</div>

