<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 6f700b43d88b -->

# Shelf::arrange

[Back to Shelf API Reference](../../shelf_api_reference)

## Signature

```cpp
Shelf Shelf::arrange(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Returns a new shelf with every entry reordered by value — the payload kind is
unchanged, only the order changes. The comparison key depends on what the shelf
holds:

- **Numeric `Series`**: sorted numerically. If there's no validity mask, this is a
  single stable argsort (`descending = !ascending`) followed by a
  [`take()`](take.md). If there *is* a validity mask, valid and `NULL` positions
  are argsorted separately (only the valid subset is compared), then concatenated
  in the order `nulls_last` dictates.
- **`Timeline`/`TimeIndex`**: sorted by epoch-nanosecond value via a stable sort,
  with the same null-grouping logic applied.
- **`Note`-kind, or a non-numeric `Series`**: sorted lexicographically by string
  key (each entry's string form), with the same null-grouping logic applied.

In every case the sort is **stable** — entries that compare equal keep their
original relative order — and `NULL` entries are grouped to one end according to
`nulls_last` rather than being compared to real values at all. A shelf with
`size() <= 1` returns unchanged immediately.

- Always stable, across every payload kind.
- `NULL` entries are never compared against real values — they're grouped
  wholesale to one end per `nulls_last`.
- `size() <= 1` short-circuits to the shelf unchanged.
- Backs both [`top()`](top.md) and [`bottom()`](bottom.md), which take a prefix of
  a descending or ascending `arrange()` call respectively.

## Parameters

**ascending** (`bool`, default `true`)

`true` sorts smallest/earliest/alphabetically-first values first; `false`
reverses the comparison.

**nulls_last** (`bool`, default `true`)

`true` places every `NULL` entry after all valid entries, regardless of
`ascending`; `false` places them before all valid entries instead.

## Returns

`Shelf`
    A new shelf of the same kind and length, reordered.

## Errors

Raises `pluss::Error` when the shelf was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Ascending numeric sort, no validity mask.

<!-- example: table/reference/shelf/arrange_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0}));
  auto out = scores.arrange();
  std::cout << out; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  30
3  50
ptype: Series
```
<!-- /example -->

### Example 2

Descending numeric sort.

<!-- example: table/reference/shelf/arrange_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto scores = Shelf(pluss::make_series({30.0, 10.0, 50.0, 20.0}));
  auto out2 = scores.arrange(false);
  std::cout << out2; std::cout << "\n";
  return 0;
}
```

Output

```text
0  50
1  30
2  20
3  10
ptype: Series
```
<!-- /example -->

### Example 3

With a validity mask, `NULL`s sort last by default regardless of `ascending`.

<!-- example: table/reference/shelf/arrange_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series({30.0, 10.0, 50.0, 20.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out3 = masked.arrange();
  std::cout << out3; std::cout << "\n";
  return 0;
}
```

Output

```text
0  20
1  30
2  50
3  NULL
ptype: Series
```
<!-- /example -->

### Example 4

`nulls_last = false` moves the `NULL` entries to the front instead.

<!-- example: table/reference/shelf/arrange_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto masked = Shelf(
      pluss::make_series({30.0, 10.0, 50.0, 20.0}),
      pluss::make_series(std::vector<bool>{true, false, true, true})
  );
  auto out4 = masked.arrange(true, false);
  std::cout << out4; std::cout << "\n";
  return 0;
}
```

Output

```text
0  NULL
1  20
2  30
3  50
ptype: Series
```
<!-- /example -->

### Example 5

`Note`-kind shelves sort lexicographically.

<!-- example: table/reference/shelf/arrange_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto words = Shelf(pluss::make_note({"banana", "apple", "cherry"}));
  auto out5 = words.arrange();
  std::cout << out5; std::cout << "\n";
  return 0;
}
```

Output

```text
0  apple
1  banana
2  cherry
ptype: Note
```
<!-- /example -->

### Example 6

The sort is stable — equal keys keep their original relative order. Here two entries tie at `20.0`; the one that appeared first in the input (originally at position 1) still precedes the one that appeared later (originally at position 3) in the sorted result.

<!-- example: table/reference/shelf/arrange_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ties = Shelf(pluss::make_series({30.0, 20.0, 10.0, 20.0}));
  auto out6 = ties.arrange();
  std::cout << out6; std::cout << "\n";
  return 0;
}
```

Output

```text
0  10
1  20
2  20
3  30
ptype: Series
```
<!-- /example -->

### Example 7

An error: a shelf without a value cannot be used.

<!-- example: table/reference/shelf/arrange_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto ties = Shelf(pluss::make_series({30.0, 20.0, 10.0, 20.0}));
  Shelf bad;
  try {
    auto out6 = bad.arrange();
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Shelf: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`Shelf::top`](top.md) / [`Shelf::bottom`](bottom.md): value-sorted previews
  built on this method.
- [`Shelf::shuffle`](shuffle.md): reorder randomly instead of by value.
- [`Shelf::take`](take.md): reorder (or subset) by explicit position.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="append.html">
    <span class="label">Previous</span>
    <span class="title">append</span>
  </a>
  <a class="next-link" href="as_duration.html">
    <span class="label">Next</span>
    <span class="title">as_duration</span>
  </a>
</div>

