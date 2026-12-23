<!-- pluss-hand-authored -->

# ShelfLabelAccessor::sort

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Reorders the **entire bound shelf** — its own values together with their
case labels — by case-label value. This is the one `ShelfLabelAccessor`
method that touches the shelf's actual data rather than just the case-label
companion sequence: every row moves together as a unit, so a value and the
case label it was originally paired with always stay matched after sorting.

- Sorting is stable: rows with equal case labels retain their original
  relative order.
- Unlike most other `ShelfLabelAccessor` methods (which only return a
  transformed view of the case labels themselves), `sort()` reorders the
  bound shelf's actual values along with its labels.

## Parameters

**ascending** (`bool`, default `true`)

Sort ascending if `true`, descending if `false`.

**nulls_last** (`bool`, default `true`)

Where null case labels sort relative to real values.

## Returns

`Shelf`
    A new shelf with the same rows as `*this`, reordered by case label.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Sort a case-labeled shelf ascending and descending.

<!-- example: table/reference/shelf_label/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  std::cout << tagged; std::cout << "\n";

  auto ascending = tagged.label().sort();
  std::cout << ascending; std::cout << "\n";

  auto descending = tagged.label().sort(false);
  std::cout << descending; std::cout << "\n";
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

 east  100
 east  150
north  90
 west  200
ptype: Series

 west  200
north  90
 east  100
 east  150
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto ascending = bad.label().sort();
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_label/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({90.0, 150.0, 200.0, 100.0}))
                    .label().set(Shelf(pluss::make_note({"north", "east", "west", "east"})));
  std::cout << tagged; std::cout << "\n";

  auto ascending = tagged.label().sort();
  std::cout << ascending; std::cout << "\n";

  auto descending = tagged.label().sort(false);
  std::cout << descending; std::cout << "\n";
  return 0;
}
```

Output

```text
north  90
 east  150
 west  200
 east  100
ptype: Series

 east  150
 east  100
north  90
 west  200
ptype: Series

 west  200
north  90
 east  150
 east  100
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::monotonic`](monotonic.md): check sortedness without
  reordering.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice.html">
    <span class="label">Previous</span>
    <span class="title">slice</span>
  </a>
  <a class="next-link" href="symdiff.html">
    <span class="label">Next</span>
    <span class="title">symdiff</span>
  </a>
</div>

