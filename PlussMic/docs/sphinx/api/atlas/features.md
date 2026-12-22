<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 54543aaa7c0f -->

# Atlas::features

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
pluss::table::Atlas pluss::table::Atlas::features(std::string_view feature) const
pluss::table::Atlas pluss::table::Atlas::features(std::initializer_list<std::string_view> features) const
pluss::table::Atlas pluss::table::Atlas::features(pluss::msharp::RangeView::Of<std::string_view> features) const
template <typename NameRange> pluss::table::Atlas pluss::table::Atlas::features(const NameRange& features) const
```

## What It Does

Keeps only the named features in every frame, in the order given. A name cannot be empty or repeated. The features can be one name, a braced list, a span of names or any range of names.

## Parameters

| Parameter | Meaning |
|---|---|
| `features` | The feature names to keep: a single `std::string_view`, `std::initializer_list<std::string_view>`, `std::span<const std::string_view>` or any range of strings. Each must exist in every frame. |

## Returns

An `Atlas` whose frames hold just those features.

## Errors

Raises `pluss::Error` when a name is empty, appears twice, or is not a feature of a frame, and when the atlas was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Braced list
- Vector of names (the range overload)
- Span of names
- Unknown feature
- Duplicate feature
- Undefined atlas

### Example 1

One name.

<!-- example: table/reference/atlas/features_1.cpp -->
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
  std::cout << data.features("visits").frame(0) << "\n";
  return 0;
}
```

Output

```text
=============
     | visits
-------------
0    | 10    
1    | 20    
2    | 30    
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 2

A braced list of feature names.

<!-- example: table/reference/atlas/features_2.cpp -->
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
  std::cout << data.features({"visits"}).frame(0) << "\n";
  return 0;
}
```

Output

```text
=============
     | visits
-------------
0    | 10    
1    | 20    
2    | 30    
-------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 3

A vector of names, in the order wanted.

<!-- example: table/reference/atlas/features_3.cpp -->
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
  const std::vector<std::string_view> wanted{"visits", "score"};
  std::cout << data.features(wanted).frame(0) << "\n";
  return 0;
}
```

Output

```text
====================
     | visits  score
--------------------
0    | 10      3    
1    | 20      1    
2    | 30      4    
--------------------
[3 cs x 2 feat]
```
<!-- /example -->

### Example 4

A span of names.

<!-- example: table/reference/atlas/features_4.cpp -->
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
  const std::vector<std::string_view> wanted{"score"};
  std::cout << data.features(std::span<const std::string_view>(wanted)).frame(0) << "\n";
  return 0;
}
```

Output

```text
============
     | score
------------
0    | 3    
1    | 1    
2    | 4    
------------
[3 cs x 1 feat]
```
<!-- /example -->

### Example 5

An error: a feature that is not there.

<!-- example: table/reference/atlas/features_5.cpp -->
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
    std::cout << data.features({"price"}).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "features: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
features: Atlas::features: unknown column 'price'
```
<!-- /example -->

### Example 6

An error: a feature named twice.

<!-- example: table/reference/atlas/features_6.cpp -->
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
    std::cout << data.features({"score", "score"}).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "features: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
features: Atlas: duplicate column name 'score'
```
<!-- /example -->

### Example 7

An error: an atlas declared without a value cannot be used.

<!-- example: table/reference/atlas/features_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  try {
    std::cout << data.features({"score"}).frame(0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "features: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
features: Atlas: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`column_names`](column_names.md): the names that are there
- [`nfeatures`](nfeatures.md): how many there are

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="empty.html">
    <span class="label">Previous</span>
    <span class="title">empty</span>
  </a>
  <a class="next-link" href="fillinf.html">
    <span class="label">Next</span>
    <span class="title">fillinf</span>
  </a>
</div>
