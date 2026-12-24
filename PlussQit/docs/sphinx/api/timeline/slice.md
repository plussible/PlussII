<!-- pluss-hand-authored -->

# Timeline::slice

[Back to Timeline API Reference](../../timeline_api_reference)

## Signature

```cpp
Timeline Timeline::slice(std::int64_t dim, std::int64_t start, std::int64_t end) const
```

## What It Does

`slice()` returns a view over one axis: the cells from `start` up to, but not including, `end` along axis `dim`. The instants keep their values and their time zone, so the result is a `Timeline` over the same stored ticks.

Nothing is copied, so the call costs the same however long the axis is. The rank does not change: slicing the rows of a `3 x 2` grid to rows 1 and 2 gives a `2 x 2` grid. The result is read-only in practice, as every Timeline is: an operation on it builds a new Timeline and leaves the source alone.

Use `slice()` for a contiguous range. For scattered or reordered positions, build the Timeline from the positions you want instead.

## Parameters

**dim** (`std::int64_t`)

The axis to slice. `0` is the outermost axis; a negative value counts from the innermost. The axis must exist.

**start** (`std::int64_t`)

The first cell kept on `dim`. A negative value counts from the end of that axis.

**end** (`std::int64_t`)

The first cell not kept. A negative value counts from the end of that axis. When `end` is not above `start` the result is empty.

## Returns

A Timeline of the same rank, with `end - start` cells on `dim`, sharing its cells with the source.

## Errors

- `dim` outside the axes of the Timeline raises `pluss::Error`.

## Practical Examples

### Example 1

A range from the middle of a vector of days.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto days = pluss::timeline::date({"2024-06-10", "2024-06-11", "2024-06-12", "2024-06-13", "2024-06-14"});
  const auto middle = days.slice(0, 1, 4);
  std::cout << middle.numel() << " cells\n" << pluss::note::print(middle.to_note_iso()) << "\n";
}
```

Output

```text
3 cells
Note(shape=[3], dim=1, numel=3, encoding=utf8)
["2024-06-11T00:00:00.000000000+00:00", "2024-06-12T00:00:00.000000000+00:00", "2024-06-13T00:00:00.000000000+00:00"]
```

### Example 2

A negative `start` counts from the end.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto days = pluss::timeline::date({"2024-06-10", "2024-06-11", "2024-06-12", "2024-06-13", "2024-06-14"});
  std::cout << pluss::note::print(days.slice(0, -2, 5).to_note_iso()) << "\n";
}
```

Output

```text
Note(shape=[2], dim=1, numel=2, encoding=utf8)
["2024-06-13T00:00:00.000000000+00:00", "2024-06-14T00:00:00.000000000+00:00"]
```

### Example 3

The time zone of the source carries over to the slice.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto local = pluss::timeline::date({"2024-06-10", "2024-06-11", "2024-06-12"}).tz_localize("America/New_York");
  const auto head = local.slice(0, 0, 2);
  std::cout << head.tz() << " " << head.numel() << "\n";
}
```

Output

```text
America/New_York 2
```

### Example 4

An axis that does not exist raises `pluss::Error`.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto days = pluss::timeline::date({"2024-06-10", "2024-06-11"});
  try {
    const auto bad = days.slice(1, 0, 1);
  } catch (const pluss::Error& e) {
    std::cout << e.message() << "\n";
  }
}
```

Output

```text
Series::slice: dim out of range. A dimension counts from 0 up to the rank minus 1; dim() gives the rank.
```

## See Also

- [`Series::slice`](../series/slice.md): the same call on a `Series`.
- [`Timeline::sizes`](sizes.md), [`Timeline::numel`](numel.md): the shape of the result.
