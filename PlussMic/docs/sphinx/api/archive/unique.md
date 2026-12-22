<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 405866cfe223 -->

# Archive::unique

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
bool pluss::kindle::Archive::unique() const noexcept
```

## What It Does

Tells whether this handle is the only one that refers to the archive's data. An archive is cheap to copy because copies share the data; after a copy, neither handle is unique.

## Parameters

None.

## Returns

A `bool`: true when no other `Archive` shares the data, false for an undefined archive.

## Errors

Does not raise.

## Practical Examples

### Example 1

A freshly built archive is unique.

<!-- example: kindle/reference/archive/unique_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

<!-- example: kindle/reference/archive/unique_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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

An undefined archive is not unique.

<!-- example: kindle/reference/archive/unique_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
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

A new archive made from a call is unique again.

<!-- example: kindle/reference/archive/unique_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Archive({
      Catalog({{"score", Stream(pluss::make_series({3.0, 1.0, 4.0}))}, {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))}}),
      Catalog({{"score", Stream(pluss::make_series({2.0, 7.0, 1.0}))}, {"visits", Stream(pluss::make_series({40.0, 50.0, 60.0}))}}),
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
  <a class="next-link" href="var_depth.html">
    <span class="label">Next</span>
    <span class="title">var_depth</span>
  </a>
</div>
