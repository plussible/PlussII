<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5451b8b41445 -->

# Atlas::column_names

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
const std::vector<std::string>& pluss::table::Atlas::column_names() const
```

## What It Does

Gives the feature names, in order. Every frame of an atlas has the same names, so this is the list for all of them.

## Parameters

None.

## Returns

A `const std::vector<std::string>&`.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

The names of a two-feature atlas.

<!-- example: table/reference/atlas/column_names_1.cpp -->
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
  for (const auto& name : data.column_names()) std::cout << name << "\n";
  return 0;
}
```

Output

```text
score
visits
```
<!-- /example -->

### Example 2

Count them.

<!-- example: table/reference/atlas/column_names_2.cpp -->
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
  std::cout << data.column_names().size() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An atlas with no frames has no names.

<!-- example: table/reference/atlas/column_names_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << data.column_names().size() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/column_names_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.column_names().size() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "column_names: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
column_names: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): the number of frames
- [`ncases`](ncases.md): cases in each frame
- [`nfeatures`](nfeatures.md): features in each frame
- [`axis0_labels`](axis0_labels.md): the depth labels

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="axis0_labels.html">
    <span class="label">Previous</span>
    <span class="title">axis0_labels</span>
  </a>
  <a class="next-link" href="defined.html">
    <span class="label">Next</span>
    <span class="title">defined</span>
  </a>
</div>
