<!-- pluss-hand-authored -->

# ShelfLabelAccessor::freq

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::freq(std::int64_t top_n = 0, bool dropnull = true) const
```

## What It Does

Counts how many times each distinct case-label value occurs, and returns
those counts sorted by frequency descending (a stable sort, so values tied
at the same count keep their original **first-occurrence** relative order,
not alphabetical order) — displayed against the value each count belongs to.
`top_n` optionally caps the result to the `top_n` most frequent values; `0`
(the default) keeps every distinct value.

- The sort is stable: values tied at the same count keep their original
  first-occurrence relative order — this is **not** an alphabetical
  tie-break (contrast with [`DataFrame::tally`](../dataframe/tally.md),
  which does break ties alphabetically).
- `top_n` truncates *after* sorting, so it always keeps the most frequent
  values, never an arbitrary prefix of the unsorted data.

## Parameters

**top_n** (`std::int64_t`, default `0`)

Maximum number of distinct values to keep, ordered by descending count. `0`
means no cap.

**dropnull** (`bool`, default `true`)

Whether to exclude a null case label from the tally.

## Returns

`Shelf`
    `Int64` counts, one per distinct case-label value, sorted descending by
    count (ties keep first-occurrence order), `display_name` `"freq"`.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Tally case labels with one repeated value.

<!-- example: table/reference/shelf_label/freq_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().freq();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
 east  2
 west  1
north  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 2

Cap the result to the 2 most frequent values with `top_n = 2`.

<!-- example: table/reference/shelf_label/freq_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto wide = Shelf(pluss::make_series({1.0, 2.0, 3.0, 4.0, 5.0, 6.0}))
                  .label().set(Shelf(pluss::make_note(
                      {"east", "west", "east", "north", "east", "south"})));

  std::cout << wide.label().freq(2);
  return 0;
}
```

Output

```text
east  3
west  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 3

Pass `dropnull = false` to include a null case label in the tally.

<!-- example: table/reference/shelf_label/freq_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
                      .label().set(Shelf(pluss::make_note({"10", "10", "x"}),
                                          pluss::make_series(std::vector<bool>{true, true, false})));

  std::cout << with_gap.label().freq();
  std::cout << with_gap.label().freq(0, false);
  return 0;
}
```

Output

```text
10  2
Name: freq, ptype: Series
  10  2
NULL  1
Name: freq, ptype: Series
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/freq_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().freq();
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

- [`ShelfLabelAccessor::distinct`](distinct.md): the same set of unique
  values, without counts, in first-occurrence rather than frequency order.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="find.html">
    <span class="label">Previous</span>
    <span class="title">find</span>
  </a>
  <a class="next-link" href="has.html">
    <span class="label">Next</span>
    <span class="title">has</span>
  </a>
</div>

