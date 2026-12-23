<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: e2daf12de567 -->

# Atlas::scribbelize

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::scribble::Axel pluss::table::Atlas::scribbelize() const
pluss::scribble::Axel pluss::table::Atlas::scribbelize(const pluss::kindle::KindelizePolicy& policy) const
```

## What It Does

Converts the atlas to an `Axel`: each frame becomes a registry and each column a slot, and the depth labels carry over. The policy is the same one [`kindelize`](kindelize.md) takes.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | A `pluss::kindle::KindelizePolicy`; its fields are on [`kindelize`](kindelize.md). |

## Returns

A `pluss::scribble::Axel` of the same depth.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

A two-date atlas.

<!-- example: table/reference/atlas/scribbelize_1.cpp -->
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
  std::cout << data.scribbelize().depth() << "\n";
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

<!-- example: table/reference/atlas/scribbelize_2.cpp -->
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
  std::cout << data.scribbelize().labels().value() << "\n";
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

The features become tracks.

<!-- example: table/reference/atlas/scribbelize_3.cpp -->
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
  std::cout << data.scribbelize().registry(0).tracks()[0] << "\n";
  return 0;
}
```

Output

```text
score
```
<!-- /example -->

### Example 4

With a policy.

<!-- example: table/reference/atlas/scribbelize_4.cpp -->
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
  pluss::kindle::KindelizePolicy policy;
  policy.attach_labels = false;
  std::cout << data.scribbelize(policy).depth() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 5

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/scribbelize_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.scribbelize() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "scribbelize: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
scribbelize: Atlas::scribbelize requires a defined Atlas
```
<!-- /example -->

## See Also

- [`kindelize`](kindelize.md): convert to an `Archive`

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="relabel_depth.html">
    <span class="label">Previous</span>
    <span class="title">relabel_depth</span>
  </a>
  <a class="next-link" href="show.html">
    <span class="label">Next</span>
    <span class="title">show</span>
  </a>
</div>
