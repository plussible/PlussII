<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: ea55bec930bf -->

# Slot::rank

[Back to Slot API Reference](../../slot_api_reference)

## Signature

```cpp
pluss::scribble::Slot pluss::scribble::Slot::rank(pluss::table::RankTieRule ties = pluss::table::RankTieRule::Average, pluss::table::RankNullRule nulls = pluss::table::RankNullRule::Keep, bool ascending = true, bool percentage = false) const
pluss::scribble::Slot pluss::scribble::Slot::rank(pluss::table::RankTieRule ties, pluss::table::RankNullRule nulls, bool ascending, bool percentage, const pluss::scribble::Policy::Kinds& kinds) const
```

## What It Does

Gives each value its place in sorted order, starting at 1.

## Parameters

| Parameter | Meaning |
|---|---|
| `ties` | What equal values get: `Average` (default) the mean of their places, `Lowest`, `Highest`, `First` in order of appearance, or `Dense` with no gaps between places. From `pluss::table::RankTieRule`. |
| `nulls` | Where missing values go: `Keep` (default) leaves them missing, `Top` ranks them first, `Bottom` last. From `pluss::table::RankNullRule`. |
| `ascending` | True (the default) gives place 1 to the smallest. |
| `percentage` | True divides the places by the number ranked. |
| `kinds` | Which cells of a mixed slot take part: `pluss::scribble::Policy::series_only` for the numbers, `pluss::scribble::Policy::note_only` for the text. A mixed slot without it is refused. The other cells come back missing. |

## Returns

A new `Slot` of places with the length of the slot.

## Errors

Raises `pluss::Error` when the slot was declared without a value. A mixed slot without a `Policy` is refused.

## Practical Examples

### Example 1

The default: equal values share the average of their places.

<!-- example: scribble/reference/slot/rank_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank() << "\n";
  return 0;
}
```

Output

```text
0  3
1  1.5
2  4
3  1.5
4  5
ptype: Series
```
<!-- /example -->

### Example 2

Every tie rule.

<!-- example: scribble/reference/slot/rank_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << "Average\n" << data.rank(pluss::table::RankTieRule::Average) << "\n";
  std::cout << "Lowest\n" << data.rank(pluss::table::RankTieRule::Lowest) << "\n";
  std::cout << "Highest\n" << data.rank(pluss::table::RankTieRule::Highest) << "\n";
  std::cout << "First\n" << data.rank(pluss::table::RankTieRule::First) << "\n";
  std::cout << "Dense\n" << data.rank(pluss::table::RankTieRule::Dense) << "\n";
  return 0;
}
```

Output

```text
Average
0  3
1  1.5
2  4
3  1.5
4  5
ptype: Series

Lowest
0  3
1  1
2  4
3  1
4  5
ptype: Series

Highest
0  3
1  2
2  4
3  2
4  5
ptype: Series

First
0  3
1  1
2  4
3  2
4  5
ptype: Series

Dense
0  2
1  1
2  3
3  1
4  4
ptype: Series
```
<!-- /example -->

### Example 3

What happens to missing values: keep them missing, or rank them first or last.

<!-- example: scribble/reference/slot/rank_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}), pluss::make_series({true, false, true, true, false}));
  std::cout << "Keep\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep) << "\n";
  std::cout << "Top\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Top) << "\n";
  std::cout << "Bottom\n" << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Bottom) << "\n";
  return 0;
}
```

Output

```text
Keep
0  2
1  NULL
2  3
3  1
4  NULL
ptype: Series

Top
0  4
1  1.5
2  5
3  3
4  1.5
ptype: Series

Bottom
0  2
1  4.5
2  3
3  1
4  4.5
ptype: Series
```
<!-- /example -->

### Example 4

Descending order, then places as fractions of the count.

<!-- example: scribble/reference/slot/rank_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto data = Slot(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}));
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, false) << "\n";
  std::cout << data.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, true, true) << "\n";
  return 0;
}
```

Output

```text
0  3
1  4.5
2  2
3  4.5
4  1
ptype: Series

0  0.6
1  0.3
2  0.8
3  0.3
4  1
ptype: Series
```
<!-- /example -->

### Example 5

A mixed slot is ranked one kind at a time.

<!-- example: scribble/reference/slot/rank_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const auto mixed = Slot::mix({3.0, "fig", 1.0, "apple", 4.0});
  std::cout << mixed.rank(pluss::table::RankTieRule::Average, pluss::table::RankNullRule::Keep, true, false, pluss::scribble::Policy::series_only) << "\n";
  return 0;
}
```

Output

```text
0  2
1  NULL
2  1
3  NULL
4  3
ptype: Series
```
<!-- /example -->

### Example 6

An error: a slot declared without a value cannot be used.

<!-- example: scribble/reference/slot/rank_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Slot;

int main() {
  const Slot data;
  try {
    std::cout << data.rank() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "rank: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
rank: Slot: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): the values in order
- [`top`](top.md): the largest values
- [`bottom`](bottom.md): the smallest values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="rand.html">
    <span class="label">Previous</span>
    <span class="title">rand</span>
  </a>
  <a class="next-link" href="rdiv.html">
    <span class="label">Next</span>
    <span class="title">rdiv</span>
  </a>
</div>
