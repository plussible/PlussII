<!-- pluss-hand-authored -->

# ShelfLabelAccessor::distinct

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
Shelf ShelfLabelAccessor::distinct(bool dropnull = true) const
```

## What It Does

Returns the bound shelf's unique case-label values, in first-occurrence
order. With `dropnull = false`, a single `NULL` is kept (at the position of
its first occurrence) if any case label is null; with the default
`dropnull = true`, `NULL` is excluded entirely.

- The result carries no case labels of its own; it prints with a plain
  default integer index.

## Parameters

**dropnull** (`bool`, default `true`)

Whether to exclude a null case label from the result. When `false`, at most
one `NULL` entry is kept.

## Returns

`Shelf`
    The distinct case-label values, in first-occurrence order, `display_name`
    `"distinct"`, plain default integer index.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Case labels with one repeated value.

<!-- example: table/reference/shelf_label/distinct_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  auto out = tagged.label().distinct();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  east
1  west
2  north
Name: distinct, ptype: Note
```
<!-- /example -->

### Example 2

Pass `dropnull = false` to keep one `NULL` entry instead of excluding it.

<!-- example: table/reference/shelf_label/distinct_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_gap = Shelf(pluss::make_series({100.0, 150.0, 200.0, 90.0}))
                      .label().set(Shelf(pluss::make_note({"10", "x", "20", "10"}),
                                          pluss::make_series(std::vector<bool>{true, false, true, true})));

  std::cout << with_gap.label().distinct();
  std::cout << with_gap.label().distinct(false);
  return 0;
}
```

Output

```text
0  10
1  20
Name: distinct, ptype: Note
0  10
1  NULL
2  20
Name: distinct, ptype: Note
```
<!-- /example -->

### Example 3

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/distinct_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    auto out = bad.label().distinct();
  } catch (const pluss::Error& e) {
    std::cout << "distinct: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
distinct: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::freq`](freq.md): the value counts behind this same
  deduplication.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="diff.html">
    <span class="label">Previous</span>
    <span class="title">diff</span>
  </a>
  <a class="next-link" href="duplicated.html">
    <span class="label">Next</span>
    <span class="title">duplicated</span>
  </a>
</div>

