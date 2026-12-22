<!-- pluss-hand-authored -->

# Nexus::from_atlas

[Back to Nexus API Reference](../../nexus_api_reference)

## Signature

```cpp
static pluss::bundle::Nexus pluss::bundle::Nexus::from_atlas(const pluss::table::Atlas& atlas)
static pluss::bundle::Nexus pluss::bundle::Nexus::from_atlas(const pluss::table::Atlas& atlas, const pluss::table::Shelf& labels)
```

## What It Does

Starts a nexus from an `Atlas`: each frame of the atlas becomes a table. The tables are named by the depth labels of the atlas, or by the labels given, or by `table_0`, `table_1`, ... when there are none.

## Parameters

| Parameter | Meaning |
|---|---|
| `atlas` | The `Atlas` whose frames become tables. |
| `labels` | A `Shelf` with one label for each frame, used as the names. Left out, the depth labels of the atlas are used. |

## Returns

A `Nexus` with one table for each frame.

## Errors

Raises `pluss::Error` when the labels do not have one entry for each frame, and when two labels give the same name.

## Practical Examples

### Example 1

An atlas with depth labels.

<!-- example: bundle/reference/nexus/from_atlas_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  }, Shelf(pluss::make_note({"mon", "tue"})));
  const auto data = Nexus::from_atlas(atlas);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
mon
tue
```
<!-- /example -->

### Example 2

An atlas with no labels.

<!-- example: bundle/reference/nexus/from_atlas_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto data = Nexus::from_atlas(atlas);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
table_0
table_1
```
<!-- /example -->

### Example 3

Labels given with the call.

<!-- example: bundle/reference/nexus/from_atlas_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto labels = Shelf(pluss::make_note({"first", "second"}));
  const auto data = Nexus::from_atlas(atlas, labels);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
first
second
```
<!-- /example -->

### Example 4

Numbers as labels.

<!-- example: bundle/reference/nexus/from_atlas_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto labels = Shelf(pluss::make_series(std::vector<std::int64_t>{2024, 2025}));
  const auto data = Nexus::from_atlas(atlas, labels);
  for (const auto& key : data.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
2024
2025
```
<!-- /example -->

### Example 5

An error: labels of the wrong length.

<!-- example: bundle/reference/nexus/from_atlas_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto labels = Shelf(pluss::make_note({"only"}));
  try {
    const auto data = Nexus::from_atlas(atlas, labels);
  } catch (const pluss::Error& e) {
    std::cout << "from_atlas: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_atlas: Nexus::from_atlas: labels length must equal atlas depth
```
<!-- /example -->

### Example 6

An error: the same label twice.

<!-- example: bundle/reference/nexus/from_atlas_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::bundle::Nexus;
using pluss::table::DataFrame;
using pluss::table::Shelf;
using pluss::table::Atlas;

int main() {
  const auto atlas = pluss::table::Atlas({
      DataFrame({{"a", Shelf(pluss::make_series({1.0, 2.0}))}}),
      DataFrame({{"a", Shelf(pluss::make_series({3.0, 4.0}))}}),
  });
  const auto labels = Shelf(pluss::make_note({"same", "same"}));
  try {
    const auto data = Nexus::from_atlas(atlas, labels);
  } catch (const pluss::Error& e) {
    std::cout << "from_atlas: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_atlas: Nexus::from_atlas: duplicate derived key 'same'
```
<!-- /example -->

## See Also

- [`to_atlas`](to_atlas.md): the other way
- [`inject`](inject.md): add the frames of an atlas to a nexus

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from.html">
    <span class="label">Previous</span>
    <span class="title">from</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
