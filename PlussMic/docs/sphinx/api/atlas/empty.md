<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 879f78c5f493 -->

# Atlas::empty

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
bool pluss::table::Atlas::empty() const
```

## What It Does

Tells whether the atlas holds no frames. An atlas whose frames have no features is not empty: it still has depth.

## Parameters

None.

## Returns

A `bool`: true when [`depth`](depth.md) is 0.

## Errors

Does not raise: an atlas declared without a value is empty.

## Practical Examples

### Example 1

A two-date atlas is not empty.

<!-- example: table/reference/atlas/empty_1.cpp -->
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
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 2

An atlas built from no frames is empty.

<!-- example: table/reference/atlas/empty_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;
using pluss::table::DataFrame;

int main() {
  const auto data = Atlas(std::vector<DataFrame>{});
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

The first two dates are not empty, the last zero dates are.

<!-- example: table/reference/atlas/empty_3.cpp -->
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
  std::cout << std::boolalpha << (data.head(2).empty()) << "\n";
  std::cout << std::boolalpha << (data.tail(0).empty()) << "\n";
  return 0;
}
```

Output

```text
false
true
```
<!-- /example -->

### Example 4

An atlas declared without a value holds no frames, so it is empty.

<!-- example: table/reference/atlas/empty_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  std::cout << std::boolalpha << (data.empty()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`depth`](depth.md): the count behind it
- [`defined`](defined.md): whether a value is present

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dropposinf.html">
    <span class="label">Previous</span>
    <span class="title">dropposinf</span>
  </a>
  <a class="next-link" href="features.html">
    <span class="label">Next</span>
    <span class="title">features</span>
  </a>
</div>
