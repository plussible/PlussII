<!-- pluss-hand-authored -->

# Duration::slice

[Back to Duration API Reference](../../duration_api_reference)

## Signature

```cpp
Duration Duration::slice(std::int64_t dim, std::int64_t start, std::int64_t end) const
```

## What It Does

`slice()` returns a view over one axis: the cells from `start` up to, but not including, `end` along axis `dim`. The cells keep their nanosecond values, so the result is a `Duration` over the same stored spans.

Nothing is copied, so the call costs the same however long the axis is. The rank does not change: slicing the rows of a `3 x 2` grid to rows 1 and 2 gives a `2 x 2` grid. The result is read-only in practice, as every Duration is: an operation on it builds a new Duration and leaves the source alone.

Use `slice()` for a contiguous range. For scattered or reordered positions, build the Duration from the positions you want instead.

## Parameters

**dim** (`std::int64_t`)

The axis to slice. `0` is the outermost axis; a negative value counts from the innermost. The axis must exist.

**start** (`std::int64_t`)

The first cell kept on `dim`. A negative value counts from the end of that axis.

**end** (`std::int64_t`)

The first cell not kept. A negative value counts from the end of that axis. When `end` is not above `start` the result is empty.

## Returns

A Duration of the same rank, with `end - start` cells on `dim`, sharing its cells with the source.

## Errors

- `dim` outside the axes of the Duration raises `pluss::Error`.

## Practical Examples

### Example 1

A range from the middle of a vector of spans.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto spans = pluss::duration::seconds({10, 20, 30, 40, 50, 60});
  const auto middle = spans.slice(0, 1, 4);
  std::cout << middle.numel() << " cells: " << pluss::note::print(middle.to_note()) << "\n";
}
```

Output

```text
3 cells: Note(shape=[3], dim=1, numel=3, encoding=utf8)
["0 days 00:00:20.000000000", "0 days 00:00:30.000000000", "0 days 00:00:40.000000000"]
```

### Example 2

A negative `start` counts from the end, and a range that ends where it starts is empty.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto spans = pluss::duration::seconds({10, 20, 30, 40, 50, 60});
  std::cout << pluss::note::print(spans.slice(0, -2, 6).to_note()) << "\n";
  std::cout << spans.slice(0, 3, 3).numel() << "\n";
}
```

Output

```text
Note(shape=[2], dim=1, numel=2, encoding=utf8)
["0 days 00:00:50.000000000", "0 days 00:01:00.000000000"]
0
```

### Example 3

Slicing the first axis of a matrix keeps whole rows and the rank.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto grid = pluss::duration::hours({1, 2, 3, 4, 5, 6}, {3, 2});
  const auto rows = grid.slice(0, 1, 3);
  std::cout << rows.sizes()[0] << " x " << rows.sizes()[1] << "\n";
  std::cout << pluss::note::print(rows.to_note()) << "\n";
}
```

Output

```text
2 x 2
Note(shape=[2, 2], dim=2, numel=4, encoding=utf8)
[
  ["0 days 03:00:00.000000000", "0 days 04:00:00.000000000"], 
  ["0 days 05:00:00.000000000", "0 days 06:00:00.000000000"]
]
```

### Example 4

An axis that does not exist raises `pluss::Error`.

```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  const auto spans = pluss::duration::seconds({10, 20, 30});
  try {
    const auto bad = spans.slice(1, 0, 1);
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
- [`Duration::sizes`](sizes.md), [`Duration::numel`](numel.md): the shape of the result.
