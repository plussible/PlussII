<!-- pluss-hand-authored -->

# ShelfLabelAccessor::align

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::align(const Shelf& target_labels, const AlignOptions& options = {}) const
```

## What It Does

A direct forward to `Shelf::align(target_labels, options)`. What it actually
does depends entirely on `options.align`:

### `AlignBy` values

| Value | Numeric value | Description |
|---|---|---|
| `Pos` | `0` | — |
| `Caselbl` | `1` | — |
| `Feature` | `2` | — |
| `Both` | `3` | — |

- **`AlignBy::Pos`** (the default): a pure **length check** — throws unless
  `target_labels.size() == this->size()`, then returns `*this` completely
  unchanged (case labels included). No reindexing happens at all.
- **`AlignBy::Caselbl`**: a genuine **label-value reindex** — every row of the
  result is matched to a row of `*this` whose current case label equals the
  corresponding entry of `target_labels`, by value, occurrence-by-occurrence
  (first target occurrence to first matching source occurrence, second to
  second, and so on). A target occurrence beyond the number of matching
  source rows — or a label absent from the source case labels entirely —
  produces `NULL` in the result (or `options.fill`, for numeric `Series`
  shelves only). The result's case labels become `target_labels` exactly.
- **`AlignBy::Feature`** / **`AlignBy::Both`**: not meaningful for a single
  `Shelf` (a `Shelf` has no features to align by); `Both` throws
  unconditionally, and `Feature` is only sensible for `DataFrame`-to-`DataFrame`
  alignment.

```{important} The default (Pos) does not reindex by label value
It is easy to assume `.label().align(target)` behaves like
`DataFrameLabelAccessor::align`, which always reindexes by value. It does not,
unless you explicitly pass `AlignOptions{.align = AlignBy::Caselbl}`. With the
default `options`, `align()` is only a length assertion — see Example 1 vs.
Example 2.
```

- The default `options.align = AlignBy::Pos` does **not** reindex by label
  value — see the important callout above.
- `AlignBy::Caselbl` matching is purely by label **value**, occurrence-by-
  occurrence — not by source row position or sort order.
- `fill` never reaches non-numeric shelves; an unmatched `Note`/`Timeline`/
  `TimeIndex` cell is always `NULL` regardless of `fill`.
- `AlignBy::Both` always throws for `Shelf`-level alignment (it's only valid
  DataFrame-to-DataFrame); `AlignBy::Feature` has no meaningful effect on a
  single `Shelf`.

## Parameters

**target_labels** (`const Shelf&`)

Under `AlignBy::Pos`, only its length matters. Under `AlignBy::Caselbl`, its
values (including repeats) become the reindex target and the result's own new
case labels.

**options** (`const AlignOptions&`)

`align` (default `AlignBy::Pos`) selects the behavior described above. `fill`
(`std::optional<double>`, default `std::nullopt`) supplies a constant for
unmatched cells under `AlignBy::Caselbl`, but only reaches numeric (`Series`)
shelves — a `Note`/`Timeline`/`TimeIndex` shelf's unmatched cells stay `NULL`
regardless.

## Returns

`Shelf`
    Under `Pos`: `*this`, unchanged. Under `Caselbl`: a new shelf reindexed
    onto `target_labels`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

The default `AlignBy::Pos` — a length check only, no reindexing.

<!-- example: table/reference/shelf_label/align_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto same_length = Shelf(pluss::make_note({"a", "b", "c", "d"}));
  auto out = tagged.label().align(same_length);
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  100
 west  200
 east  150
north  90
ptype: Series
```
<!-- /example -->

### Example 2

`AlignBy::Caselbl` — a genuine label-value reindex, with a repeat and one label absent from the source.

<!-- example: table/reference/shelf_label/align_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  AlignOptions by_label;
  by_label.align = AlignBy::Caselbl;

  auto target = Shelf(pluss::make_note({"west", "east", "south"}));
  auto out2 = tagged.label().align(target, by_label);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
 west  200
 east  100
south  NULL
ptype: Series
```
<!-- /example -->

### Example 3

The same reindex with a numeric `fill` for unmatched cells.

<!-- example: table/reference/shelf_label/align_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto target = Shelf(pluss::make_note({"west", "east", "south"}));
  AlignOptions with_fill;
  with_fill.align = AlignBy::Caselbl;
  with_fill.fill = 0.0;

  auto out3 = tagged.label().align(target, with_fill);
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
 west  200
 east  100
south  0
ptype: Series
```
<!-- /example -->

### Example 4

A length mismatch under the default `AlignBy::Pos` throws.

<!-- example: table/reference/shelf_label/align_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  auto wrong_length = Shelf(pluss::make_note({"a", "b"}));
  try {
    auto bad = tagged.label().align(wrong_length);
  } catch (const pluss::Error& e) {
    std::string msg(e.message());
    std::cout << msg.substr(0, msg.find('\n')) << "\n";
  }
  return 0;
}
```

Output

```text
Shelf::align: positional alignment requires identical lengths
```
<!-- /example -->

### Example 5

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/align_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto same_length = Shelf(pluss::make_note({"a", "b", "c", "d"}));
  Shelf bad;
  try {
    auto out = bad.label().align(same_length);
  } catch (const pluss::Error& e) {
    std::cout << "align: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align: Shelf::align: source Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`Shelf::align`](../shelf/align.md): the direct, non-accessor form this
  method forwards to.
- [`ShelfLabelAccessor::set`](set.md): attach the case labels that `align()`
  reindexes against.

<div class="pluss-inline-prev-next">
  <a class="next-link" href="diff.html">
    <span class="label">Next</span>
    <span class="title">diff</span>
  </a>
</div>

