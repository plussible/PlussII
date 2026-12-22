<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 05ca394cae3e -->

# Atlas::kindelize

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::kindle::Archive pluss::table::Atlas::kindelize() const
pluss::kindle::Archive pluss::table::Atlas::kindelize(const pluss::kindle::KindelizePolicy& policy) const
```

## What It Does

Converts the atlas to an `Archive`: each frame becomes a catalog, each column a stream, and the depth labels carry over. The policy says whether case labels are attached to the streams and whether they are also written out as a key.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `pluss::kindle::KindelizePolicy`: `attach_labels` (default true), `materialize_label` (default false) and `label_key` (default `"_label"`). |

### pluss::kindle::KindelizePolicy fields

| Field | Type | Default | Effect and when to change it |
|---|---|---|---|
| `attach_labels` | `bool` | `true` | Keep the case labels of each frame on the streams it becomes. |
| `materialize_label` | `bool` | `false` | Also write the case labels out as a key of the catalog. |
| `label_key` | `std::string` | `"_label"` | The name of that key; used when `materialize_label` is true. |

## Returns

A `pluss::kindle::Archive` of the same depth.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

A two-date atlas.

<!-- example: table/reference/atlas/kindelize_1.cpp -->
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
  std::cout << data.kindelize().depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

Depth labels carry over.

<!-- example: table/reference/atlas/kindelize_2.cpp -->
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
  std::cout << data.kindelize().label().values() << "\n";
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

The features become keys.

<!-- example: table/reference/atlas/kindelize_3.cpp -->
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
  std::cout << data.kindelize().catalog(0).keys()[0] << "\n";
  return 0;
}
```

Output

```text
score
```
<!-- /example -->

### Example 4

A policy that writes the case labels out as a key.

<!-- example: table/reference/atlas/kindelize_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  pluss::kindle::KindelizePolicy policy;
  policy.materialize_label = true;
  policy.label_key = "day";
  const auto archive = data.kindelize(policy);
  const auto catalog = archive.catalog(0);
  for (const auto& key : catalog.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
price
day
```
<!-- /example -->

### Example 5

A policy that leaves the case labels off.

<!-- example: table/reference/atlas/kindelize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;
using pluss::table::Shelf;

int main() {
  const auto data = Atlas({
      DataFrame({{"price", Shelf(pluss::make_series({1.0, 2.0}))}}, Shelf(pluss::make_timeline({"2024-01-01T00:00:00Z", "2024-01-02T00:00:00Z"}))),
  });
  pluss::kindle::KindelizePolicy policy;
  policy.attach_labels = false;
  const auto archive = data.kindelize(policy);
  const auto catalog = archive.catalog(0);
  for (const auto& key : catalog.keys()) std::cout << key << "\n";
  return 0;
}
```

Output

```text
price
```
<!-- /example -->

### Example 6

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/kindelize_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.kindelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "kindelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
kindelize: Atlas::kindelize requires a defined Atlas
```
<!-- /example -->

## See Also

- [`scribbelize`](scribbelize.md): convert to an `Axel`

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="isposinf.html">
    <span class="label">Previous</span>
    <span class="title">isposinf</span>
  </a>
  <a class="next-link" href="label.html">
    <span class="label">Next</span>
    <span class="title">label</span>
  </a>
</div>
