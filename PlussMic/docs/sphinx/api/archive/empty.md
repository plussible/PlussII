<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 879f78c5f493 -->

# Archive::empty

[Back to Archive API Reference](../../archive_api_reference)

## Signature

```cpp
bool pluss::kindle::Archive::empty() const
```

## What It Does

Tells whether the archive holds no catalogs. An archive whose catalogs have no keys is not empty: it still has depth.

## Parameters

None.

## Returns

A `bool`: true when [`depth`](depth.md) is 0.

## Errors

Raises `pluss::Error` when the archive was declared without a value.

## Practical Examples

### Example 1

A two-date archive is not empty.

<!-- example: kindle/reference/archive/empty_1.cpp -->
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

An archive built from no catalogs is empty.

<!-- example: kindle/reference/archive/empty_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;
using pluss::kindle::Catalog;

int main() {
  const auto data = Archive(std::vector<Catalog>{});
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

<!-- example: kindle/reference/archive/empty_3.cpp -->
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

An error: an archive declared without a value cannot be used.

<!-- example: kindle/reference/archive/empty_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Archive;

int main() {
  const Archive data;
  try {
    std::cout << std::boolalpha << (data.empty()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "empty: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
empty: Archive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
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
  <a class="next-link" href="ffill.html">
    <span class="label">Next</span>
    <span class="title">ffill</span>
  </a>
</div>
