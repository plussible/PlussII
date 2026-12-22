<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: aa227b7d86b8 -->

# AtlasLabelAccessor::sort

[Back to AtlasLabelAccessor API Reference](../../atlas_label_accessor_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::AtlasLabelAccessor::sort(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Orders the frames, and their labels with them, by label value. An atlas without labels can only be reversed.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (default) orders from smallest; false from largest. |
| `nulls_last` | True (default) puts missing labels last; false puts them first. |

## Returns

An `Atlas` in the new order.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Ascending, the default.

<!-- example: table/reference/atlas_label/sort_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.label().sort().label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
2  wed
ptype: Note
```
<!-- /example -->

### Example 2

Descending.

<!-- example: table/reference/atlas_label/sort_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.label().sort(false).label().values() << "\n";
  return 0;
}
```

Output

```text
0  wed
1  tue
2  mon
ptype: Note
```
<!-- /example -->

### Example 3

The frames move with their labels.

<!-- example: table/reference/atlas_label/sort_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.label().sort().frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 2    
1    | 7    
------------
[2 cs x 1 feat]
```
<!-- /example -->

### Example 4

Missing labels go last by default; `nulls_last` false puts them first.

<!-- example: table/reference/atlas_label/sort_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_series({2.0, 1.0, 3.0}), pluss::make_series({true, false, true})));
  std::cout << data.label().sort().label().values() << "\n";
  std::cout << data.label().sort(true, false).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2
1  3
2  NULL
ptype: Series

0  NULL
1  2
2  3
ptype: Series
```
<!-- /example -->

### Example 5

With no labels, descending reverses the frames.

<!-- example: table/reference/atlas_label/sort_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"score", Shelf(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Shelf(pluss::make_series({10.0, 20.0, 30.0}))}}),
      DataFrame({{"score", Shelf(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Shelf(pluss::make_series({40.0, 50.0, 60.0}))}}),
  });
  std::cout << data.label().sort(false).frame(0) << "\n";
  return 0;
}
```

Output

```text
====================
     | score  visits
--------------------
0    | 2      40    
1    | 7      50    
2    | 1      60    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas_label/sort_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.label().sort().frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort: Atlas::label: atlas is undefined. It has no value: it was declared without one, or its value was moved to another variable. Give it a value before passing it.
```
<!-- /example -->

## See Also

- [`has`](has.md): a neighbour
- [`values`](values.md): a neighbour
- [`set`](set.md): a neighbour
- [`range`](range.md): a neighbour
- [`reset`](reset.md): a neighbour
- [`align`](align.md): a neighbour
- [`find`](find.md): a neighbour
- [`pos`](pos.md): a neighbour
- [`slice`](slice.md): a neighbour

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
