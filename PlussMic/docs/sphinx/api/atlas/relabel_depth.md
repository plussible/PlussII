<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 0bc2e4ad2def -->

# Atlas::relabel_depth

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::relabel_depth(const pluss::table::Shelf& labels) const
```

## What It Does

Replaces the depth labels with new ones, one for each frame. The frames are untouched.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | A `Shelf` with one value for each frame. |

## Returns

An `Atlas` with the new labels.

## Errors

Raises `pluss::Error` when the count of labels differs from the depth, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Give an unlabelled atlas text labels.

<!-- example: table/reference/atlas/relabel_depth_1.cpp -->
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
  std::cout << data.relabel_depth(Shelf(pluss::make_note({"mon", "tue"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  mon
1  tue
ptype: Note
```
<!-- /example -->

### Example 2

Replace labels that are already there.

<!-- example: table/reference/atlas/relabel_depth_2.cpp -->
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
      DataFrame({{"score", Shelf(pluss::make_series({5.0, 5.0, 9.0}))}, {"visits", Shelf(pluss::make_series({70.0, 80.0, 90.0}))}}),
  },
      Shelf(pluss::make_note({"mon", "tue", "wed"})));
  std::cout << data.relabel_depth(Shelf(pluss::make_note({"a", "b", "c"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  a
1  b
2  c
ptype: Note
```
<!-- /example -->

### Example 3

Number labels.

<!-- example: table/reference/atlas/relabel_depth_3.cpp -->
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
  std::cout << data.relabel_depth(Shelf(pluss::make_series({2024.0, 2025.0}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  2024
1  2025
ptype: Series
```
<!-- /example -->

### Example 4

An error: one label for each frame is needed.

<!-- example: table/reference/atlas/relabel_depth_4.cpp -->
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
  try {
    std::cout << data.relabel_depth(Shelf(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "relabel_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
relabel_depth: Atlas: axis0 labels length must equal depth
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/relabel_depth_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.relabel_depth(Shelf(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "relabel_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
relabel_depth: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`align_depth`](align_depth.md): reorder by label
- [`sort_depth`](sort_depth.md): order by label
- [`label`](label.md): the accessor for the labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="plot.html">
    <span class="label">Previous</span>
    <span class="title">plot</span>
  </a>
  <a class="next-link" href="scribbelize.html">
    <span class="label">Next</span>
    <span class="title">scribbelize</span>
  </a>
</div>
