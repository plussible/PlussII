<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d37344265293 -->

# Atlas::nfeatures

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
std::int64_t pluss::table::Atlas::nfeatures() const
```

## What It Does

Counts the features every frame holds. Every frame of an atlas has the same features, so there is always a single answer.

## Parameters

None.

## Returns

An `int64_t`: the common number of features, 0 for an atlas with no frames.

## Errors

Raises `pluss::Error` when the atlas was declared without a value.

## Practical Examples

### Example 1

A two-date atlas.

<!-- example: table/reference/atlas/nfeatures_1.cpp -->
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
  std::cout << data.nfeatures() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

The count does not change when frames are dropped.

<!-- example: table/reference/atlas/nfeatures_2.cpp -->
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
  std::cout << data.head(1).nfeatures() << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 3

An atlas with no frames.

<!-- example: table/reference/atlas/nfeatures_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << data.nfeatures() << "\n";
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

<!-- example: table/reference/atlas/nfeatures_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.nfeatures() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nfeatures: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nfeatures: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`depth`](depth.md): a related count
- [`ncases`](ncases.md): a related count
- [`column_names`](column_names.md): a related count

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ncases.html">
    <span class="label">Previous</span>
    <span class="title">ncases</span>
  </a>
  <a class="next-link" href="notinf.html">
    <span class="label">Next</span>
    <span class="title">notinf</span>
  </a>
</div>
