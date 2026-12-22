<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1f797989ebb7 -->

# Atlas::align_depth

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::align_depth(const pluss::table::Shelf& labels) const
```

## What It Does

Reorders or selects the frames by their labels: the result holds one frame for each label given, in that order. A label listed twice repeats its frame.

## Parameters

| Parameter | Meaning |
|---|---|
| `labels` | The labels wanted, in the order wanted. |

## Returns

An `Atlas` with the frames of the labels given, labelled by them.

## Errors

Raises `pluss::Error` when the atlas has no labels, when a label is not found, and when the atlas was declared without a value.

## Practical Examples

### Example 1

Put the days in a chosen order.

<!-- example: table/reference/atlas/align_depth_1.cpp -->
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
  std::cout << data.align_depth(Shelf(pluss::make_note({"wed", "mon", "tue"}))).label().values() << "\n";
  return 0;
}
```

Output

```text
0  wed
1  mon
2  tue
ptype: Note
```
<!-- /example -->

### Example 2

Keep only some days.

<!-- example: table/reference/atlas/align_depth_2.cpp -->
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
  std::cout << data.align_depth(Shelf(pluss::make_note({"tue"}))).depth() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

A label listed twice repeats its frame.

<!-- example: table/reference/atlas/align_depth_3.cpp -->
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
  std::cout << data.align_depth(Shelf(pluss::make_note({"mon", "mon"}))).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 4

An error: a label the atlas does not have.

<!-- example: table/reference/atlas/align_depth_4.cpp -->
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
  try {
    std::cout << data.align_depth(Shelf(pluss::make_note({"sun"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Atlas::align_depth: label not found 'sun'
```
<!-- /example -->

### Example 5

An error: the atlas has no labels.

<!-- example: table/reference/atlas/align_depth_5.cpp -->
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
    std::cout << data.align_depth(Shelf(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Atlas::align_depth: current atlas has no depth labels
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/align_depth_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::Shelf;

int main() {
  const Atlas data;
  try {
    std::cout << data.align_depth(Shelf(pluss::make_note({"mon"}))) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "align_depth: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
align_depth: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`relabel_depth`](relabel_depth.md): replace the depth labels
- [`sort_depth`](sort_depth.md): order by label
- [`label`](label.md): the accessor for the labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="aggregate_depth.html">
    <span class="label">Previous</span>
    <span class="title">aggregate_depth</span>
  </a>
  <a class="next-link" href="axis0_labels.html">
    <span class="label">Next</span>
    <span class="title">axis0_labels</span>
  </a>
</div>
