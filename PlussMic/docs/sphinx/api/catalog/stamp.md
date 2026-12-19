<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: bd286dc1ef2e -->

# Catalog::stamp

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::uint64_t pluss::kindle::Catalog::stamp() const
```

## What It Does

Gives a cheap token for the storage behind the catalog: the same for handles that share it while nothing is edited, different for a separate rebuild with the same values. Use it as a cache key while a copy of the catalog is kept alive; use `fingerprint` to compare contents.

## Parameters

None.

## Returns

A 64-bit number.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A catalog and a copy of the handle share storage, so the stamp is the same.

<!-- example: kindle/reference/catalog/stamp_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  const auto same = data;
  std::cout << std::boolalpha << (data.stamp() == same.stamp()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

A deep copy has its own storage, so its stamp differs although the contents are equal.

<!-- example: kindle/reference/catalog/stamp_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << std::boolalpha << (data.stamp() == data.copy().stamp()) << " " << (data.fingerprint() == data.copy().fingerprint()) << "\n";
  return 0;
}
```

Output

```text
false true
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/stamp_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.stamp() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stamp: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stamp: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fingerprint`](fingerprint.md): compare contents
- [`identity`](identity.md): the handle itself

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="stack.html">
    <span class="label">Previous</span>
    <span class="title">stack</span>
  </a>
  <a class="next-link" href="stats.html">
    <span class="label">Next</span>
    <span class="title">stats</span>
  </a>
</div>
