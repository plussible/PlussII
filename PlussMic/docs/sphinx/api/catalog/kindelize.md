<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 79eba0a7d8ac -->

# Catalog::kindelize

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::kindelize() const
```

## What It Does

Gives the catalog as a catalog. It exists so the same call turns a table, a stream or a slot into its catalog form and leaves a catalog as it is.

## Parameters

None.

## Returns

The same `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Plain data: a catalog is itself.

<!-- example: kindle/reference/catalog/kindelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0}))},
  });
  const auto again = data.kindelize();
  std::cout << std::boolalpha << data.equals(again) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 2

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/kindelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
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
kindelize: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): turn a catalog into a DataFrame
- [`scribbelize`](scribbelize.md): turn it into a Registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keywords.html">
    <span class="label">Previous</span>
    <span class="title">keywords</span>
  </a>
  <a class="next-link" href="kurtosis.html">
    <span class="label">Next</span>
    <span class="title">kurtosis</span>
  </a>
</div>
