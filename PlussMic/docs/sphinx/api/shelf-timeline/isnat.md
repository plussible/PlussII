<!-- pluss-hand-authored -->

# ShelfTimelineAccessor::isnat

[Back to ShelfTimelineAccessor API Reference](../../shelf_timeline_accessor_api_reference)

## Signature

```cpp
Shelf ShelfTimelineAccessor::isnat() const
```

## What It Does

Replaces the bound shelf with a boolean `Series` flagging whether each row is
`NaT` (missing timestamp).

- **`isnat()` is one of the few `.tl()` methods whose own output is never
  masked to `"NULL"`** — the whole point of the method is to answer "is this
  row missing," so the row that *is* `NaT` shows `true`, not `NULL`. A row that is missing in the
  shelf's validity mask (a `NULL` timestamp) shows `true` as well. Nearly
  every other `.tl()` method (the calendar-field extractors, `fmt()`,
  `epoch()`, and so on) instead shows `"NULL"` for a `NaT` row.
- `.tl()` requires the bound shelf to already be `Timeline`-kind —
  the accessor's constructor throws otherwise.

## Parameters

`None`

## Returns

`Shelf`
    A new `Bool`-typed `Series` shelf, same length as the bound shelf:
    `true` where the row is `NaT`, `false` otherwise.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Flag which rows are `NaT`.

<!-- example: table/reference/shelf_timeline/isnat_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-10T08:00:00Z", "", "2024-03-05T17:30:00Z"}));
  auto out = events.tl().isnat();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

### Example 2

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_timeline/isnat_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({
      "2024-01-10T08:00:00Z", "", "2024-03-05T17:30:00Z"}));
  Shelf bad;
  try {
    auto out = bad.tl().isnat();
  } catch (const pluss::Error& e) {
    std::cout << "isnat: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
isnat: Shelf::tl: Shelf is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

### Example 3

The same call on the entries in the opposite order.

<!-- example: table/reference/shelf_timeline/isnat_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto events = Shelf(pluss::make_timeline({"2024-03-05T17:30:00Z", "", "2024-01-10T08:00:00Z"}));
  auto out = events.tl().isnat();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  false
1  true
2  false
ptype: Series
```
<!-- /example -->

## See Also

- [`ShelfTimelineAccessor::valid`](valid.md): the logical inverse (with the
  same never-`NULL` behavior).

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="hour.html">
    <span class="label">Previous</span>
    <span class="title">hour</span>
  </a>
  <a class="next-link" href="iso.html">
    <span class="label">Next</span>
    <span class="title">iso</span>
  </a>
</div>

