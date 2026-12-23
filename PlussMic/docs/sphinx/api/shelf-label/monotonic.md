<!-- pluss-hand-authored -->

# ShelfLabelAccessor::monotonic

[Back to ShelfLabelAccessor API Reference](../../shelf_label_accessor_api_reference)

## Signature

```cpp
bool ShelfLabelAccessor::monotonic(bool ascending = true, bool strict = false, bool nulls_last = true) const
```

## What It Does

Checks whether the bound shelf's case labels are sorted, according to
`ascending` and `strict`.

- Operates on the bound shelf's case labels, not its own data.

## Parameters

**ascending** (`bool`, default `true`)

Check ascending order if `true`, descending if `false`.

**strict** (`bool`, default `false`)

If `true`, equal adjacent case labels fail the check (strictly
increasing/decreasing); if `false`, equal adjacent values are allowed.

**nulls_last** (`bool`, default `true`)

Where a null case label is expected to sort relative to real values.

## Returns

`bool`
    Whether the case labels satisfy the requested order.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

An unsorted case-label axis, and a sorted rearrangement of the same values.

<!-- example: table/reference/shelf_label/monotonic_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));

  std::cout << tagged.label().monotonic();

  auto sorted = tagged.label().sort();
  std::cout << sorted.label().monotonic();
  return 0;
}
```

Output

```text
01
```
<!-- /example -->

### Example 2

Use `strict = true` to reject equal adjacent case labels.

<!-- example: table/reference/shelf_label/monotonic_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_repeat = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                          .label().set(Shelf(pluss::make_note({"east", "east", "north", "west"})));

  std::cout << with_repeat.label().monotonic();
  std::cout << with_repeat.label().monotonic(true, true);
  return 0;
}
```

Output

```text
10
```
<!-- /example -->

### Example 3

Pass `nulls_last = false` to change where a null case label is expected to sort.

<!-- example: table/reference/shelf_label/monotonic_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto with_null = Shelf(pluss::make_series({1.0, 2.0, 3.0}))
                        .label().set(Shelf(pluss::make_series(
                            {10.0, 20.0, 0.0}), pluss::make_series(std::vector<bool>{true, true, false})));

  std::cout << with_null.label().monotonic();
  std::cout << with_null.label().monotonic(true, false, false);
  return 0;
}
```

Output

```text
10
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_label/monotonic_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto tagged = Shelf(pluss::make_series({100.0, 200.0, 150.0, 90.0}))
                    .label().set(Shelf(pluss::make_note({"east", "west", "east", "north"})));
  Shelf bad;
  try {
    std::cout << bad.label().monotonic();
  } catch (const pluss::Error& e) {
    std::cout << "monotonic: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
monotonic: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`ShelfLabelAccessor::sort`](sort.md): make the case labels monotonic.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="map.html">
    <span class="label">Previous</span>
    <span class="title">map</span>
  </a>
  <a class="next-link" href="notnull.html">
    <span class="label">Next</span>
    <span class="title">notnull</span>
  </a>
</div>

