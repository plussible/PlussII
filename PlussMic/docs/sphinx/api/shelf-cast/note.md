<!-- pluss-hand-authored -->

# ShelfCastAccessor::note

[Back to ShelfCastAccessor API Reference](../../shelf_cast_accessor_api_reference)

## Signature

```cpp
Shelf ShelfCastAccessor::note() const
```

## What It Does

Converts the bound shelf to a `Note`-kind shelf, that is, to text:

- a `Note` shelf is returned unchanged;
- a `Series` shelf is formatted value by value, each number written as its own text;
- a `Timeline` shelf is written as ISO timestamps;
- a `Duration` shelf is written as ISO-8601 durations.

Every source kind can be converted, so this method has no error cases of its own.

- Converting a shelf that is already a `Note` is a cheap identity.
- `NULL` rows stay `NULL`.

## Parameters

`None`

## Returns

`Shelf`
    A new `Note`-kind shelf with the same length and the same `NULL` positions as the bound shelf.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Format a numeric shelf as text.

<!-- example: table/reference/shelf_cast/note_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({1.5, 2.5}));

  std::cout << amounts.cast().note();
  return 0;
}
```

Output

```text
0  1.5
1  2.5
ptype: Note
```
<!-- /example -->

### Example 2

Format a `Duration` shelf as ISO-8601 durations.

<!-- example: table/reference/shelf_cast/note_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto lengths = Shelf(pluss::duration::nanos(std::vector<std::int64_t>{1500000000}, {1}));

  std::cout << lengths.cast().note();
  return 0;
}
```

Output

```text
0  PT1.5S
ptype: Note
```
<!-- /example -->

### Example 3

Format a `Timeline` shelf as ISO timestamps.

<!-- example: table/reference/shelf_cast/note_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto stamps = Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z"}));

  std::cout << stamps.cast().note();
  return 0;
}
```

Output

```text
0  2024-01-01T00:00:00.0~
ptype: Note
```
<!-- /example -->

### Example 4

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf_cast/note_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto amounts = Shelf(pluss::make_series({1.5, 2.5}));
  Shelf bad;
  try {
    std::cout << bad.cast().note();
  } catch (const pluss::Error& e) {
    std::cout << "note: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
note: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::cast`](../shelf/cast.md): enters the accessor and supplies the `ShelfCastOptions`.
- [`ShelfCastAccessor::series`](series.md), [`timeline`](timeline.md),
  [`duration`](duration.md): the other targets.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="duration.html">
    <span class="label">Previous</span>
    <span class="title">duration</span>
  </a>
  <a class="next-link" href="series.html">
    <span class="label">Next</span>
    <span class="title">series</span>
  </a>
</div>

