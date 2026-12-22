<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d98a09cd6cd3 -->

# Atlas::sort_depth

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::sort_depth(bool ascending = true, bool nulls_last = true) const
```

## What It Does

Orders the frames by their depth labels, taking each frame with its label. Without labels, the frames are ordered by their position.

## Parameters

| Parameter | Meaning |
|---|---|
| `ascending` | True (default) orders smallest first; false orders largest first. |
| `nulls_last` | True (default) puts missing labels last; false puts them first. |

## Returns

An `Atlas` with the frames in label order.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

Ascending, the default.

<!-- example: table/reference/atlas/sort_depth_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth().label().values() << "\n";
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

<!-- example: table/reference/atlas/sort_depth_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_note({"wed", "mon", "tue"})));
  std::cout << data.sort_depth(false).label().values() << "\n";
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

<!-- example: table/reference/atlas/sort_depth_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
  },
      Shelf(pluss::make_note({"b", "a"})));
  std::cout << data.sort_depth().frame(0) << "\n";
  return 0;
}
```

Output

```text
===========
     | a   
-----------
0    | 2   
-----------
[1 cs x 1 feat]
```
<!-- /example -->

### Example 4

Missing labels go last by default; `nulls_last` false puts them first.

<!-- example: table/reference/atlas/sort_depth_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0}))}}),
  },
      Shelf(pluss::make_series({2.0, 1.0, 3.0}), pluss::make_series({true, false, true})));
  std::cout << data.sort_depth().label().values() << "\n";
  std::cout << data.sort_depth(true, false).label().values() << "\n";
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

<!-- example: table/reference/atlas/sort_depth_5.cpp -->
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
  std::cout << data.sort_depth(false).frame(0) << "\n";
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

<!-- example: table/reference/atlas/sort_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.sort_depth() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "sort_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
sort_depth: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`relabel_depth`](relabel_depth.md): replace the depth labels
- [`align_depth`](align_depth.md): reorder by label
- [`label`](label.md): the accessor for the labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="slice_frames.html">
    <span class="label">Previous</span>
    <span class="title">slice_frames</span>
  </a>
  <a class="next-link" href="squeeze.html">
    <span class="label">Next</span>
    <span class="title">squeeze</span>
  </a>
</div>
