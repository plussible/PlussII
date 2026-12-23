<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 95276c24cfe8 -->

# DataFrame::unsqueeze

[Back to DataFrame API Reference](../../dataframe_api_reference)

## Signature

```cpp
Atlas DataFrame::unsqueeze() const
Atlas DataFrame::unsqueeze(const Shelf& depth_labels) const
```

## What It Does

Wraps the current frame into a depth-`1` `Atlas` — `pluss::table`'s stacked,
multi-frame container — so it can participate in APIs that expect an `Atlas` rather
than a lone `DataFrame`. `unsqueeze()` is literally `Atlas({*this})`; the
`depth_labels` overload is `Atlas({*this}, depth_labels)`, additionally naming that
one depth layer.

- `unsqueeze()` never copies or transforms the frame's data — the atlas's one layer
  is exactly this frame, unchanged.
- The `depth_labels` overload requires exactly one label (`size() == 1`); passing a
  `Shelf` of any other length throws `"DataFrame::unsqueeze: depth labels must have
  size 1"`.
- This is the natural entry point when an API expects an `Atlas` (for example,
  multi-frame plotting or archival) but the data in hand is currently a single
  `DataFrame`.

## Parameters

**depth_labels** (`const Shelf&`, one-argument overload only)

A single label naming the frame's one depth layer. Must be defined and have exactly
`size() == 1`, or the call throws.

## Returns

`Atlas`
    A new atlas of `depth() == 1`, whose one frame (`.frame(0)`) is exactly this
    frame.

## Errors

Raises `pluss::Error` when the frame was declared without a value, or its value was moved to another variable.

## Practical Examples

### Example 1

Lift a frame into a one-layer atlas with no depth label.

<!-- example: table/reference/dataframe/unsqueeze_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;

  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });

  auto atlas = orders.unsqueeze();
  std::cout << atlas.depth() << "\n";
  std::cout << atlas.frame(0).equals(orders) << "\n";
  std::cout << atlas.axis0_labels().has_value() << "\n";
  return 0;
}
```

Output

```text
1
1
0
```
<!-- /example -->

### Example 2

Attach a depth label to that one layer.

<!-- example: table/reference/dataframe/unsqueeze_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  auto labeled_atlas = orders.unsqueeze(Shelf(pluss::make_note({"train"})));
  std::cout << labeled_atlas.axis0_labels().has_value() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

An error: a frame without a value cannot be used.

<!-- example: table/reference/dataframe/unsqueeze_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

int main() {
  using namespace pluss::table;
  auto orders = DataFrame({
      {"id",    Shelf(pluss::make_series({1, 2, 3}))},
      {"sales", Shelf(pluss::make_series({100.0, 120.0, 90.0}))},
  });
  DataFrame bad;
  try {
    auto labeled_atlas = bad.unsqueeze(Shelf(pluss::make_note({"train"})));
  } catch (const pluss::Error& e) {
    std::cout << "unsqueeze: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
unsqueeze: DataFrame::unsqueeze requires a defined DataFrame
```
<!-- /example -->

## See Also

- [`DataFrame::kindelize`](kindelize.md): a different "leave the `DataFrame`
  representation" conversion, into a `Catalog` of independent streams instead of an
  `Atlas`.

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unify.html">
    <span class="label">Previous</span>
    <span class="title">unify</span>
  </a>
  <a class="next-link" href="unstack.html">
    <span class="label">Next</span>
    <span class="title">unstack</span>
  </a>
</div>

