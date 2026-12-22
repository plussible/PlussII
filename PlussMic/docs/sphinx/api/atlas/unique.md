<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Atlas::unique

[Back to Atlas API Reference](../../atlas_api_reference)

## Signature

```cpp
bool pluss::table::Atlas::unique() const noexcept
```

## What It Does

Tells whether this handle is the only one that refers to the atlas's data. An atlas is cheap to copy because copies share the data; after a copy, neither handle is unique.

## Parameters

None.

## Returns

A `bool`: true when no other `Atlas` shares the data, false for an undefined atlas.

## Errors

Does not raise.

## Practical Examples

### Example 1

A freshly built atlas is unique.

<!-- example: table/reference/atlas/unique_1.cpp -->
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
  std::cout << std::boolalpha << (data.unique()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A copy shares the data, so neither handle is unique.

<!-- example: table/reference/atlas/unique_2.cpp -->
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
  const auto copy = data;
  std::cout << std::boolalpha << (data.unique()) << "\n";
  std::cout << std::boolalpha << (copy.unique()) << "\n";
  return 0;
}
```

Output

```text
false
false
```
<!-- /example -->

### Example 3

An undefined atlas is not unique.

<!-- example: table/reference/atlas/unique_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::table::Atlas;

int main() {
  const Atlas data;
  std::cout << std::boolalpha << (data.unique()) << "\n";
  return 0;
}
```

Output

```text
false
```
<!-- /example -->

### Example 4

A new atlas made from a call is unique again.

<!-- example: table/reference/atlas/unique_4.cpp -->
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
  const auto changed = data.dropnull();
  std::cout << std::boolalpha << (changed.unique()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

## See Also

- [`defined`](defined.md): whether a value is present

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="ts.html">
    <span class="label">Previous</span>
    <span class="title">ts</span>
  </a>
</div>
