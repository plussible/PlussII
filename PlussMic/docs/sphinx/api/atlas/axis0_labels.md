<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fca3adb63416 -->

# Atlas::axis0_labels

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
const std::optional<pluss::table::Shelf>& pluss::table::Atlas::axis0_labels() const
```

## What It Does

Gives the depth labels as an optional `Shelf`: the names, dates or numbers that say which frame is which. It holds no value when the atlas has no labels. [`label`](label.md) is the accessor that sets and edits them.

## Parameters

None.

## Returns

A `const std::optional<Shelf>&`: empty when there are no labels, otherwise a `Shelf` with one value for each frame.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

A labelled atlas holds a value.

<!-- example: table/reference/atlas/axis0_labels_1.cpp -->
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
  std::cout << std::boolalpha << (data.axis0_labels().has_value()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

Read the labels.

<!-- example: table/reference/atlas/axis0_labels_2.cpp -->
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
  std::cout << *data.axis0_labels() << "\n";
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

### Example 3

An atlas built without labels has none.

<!-- example: table/reference/atlas/axis0_labels_3.cpp -->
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
  std::cout << std::boolalpha << (data.axis0_labels().has_value()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/axis0_labels_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.axis0_labels().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "axis0_labels: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
axis0_labels: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): the number of frames
- [`ncases`](ncases.md): cases in each frame
- [`nfeatures`](nfeatures.md): features in each frame
- [`column_names`](column_names.md): the feature names

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="align_depth.html">
    <span class="label">Previous</span>
    <span class="title">align_depth</span>
  </a>
  <a class="next-link" href="column_names.html">
    <span class="label">Next</span>
    <span class="title">column_names</span>
  </a>
</div>
