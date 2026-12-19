<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 60f7519b3236 -->

# Catalog::end

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
const_iterator pluss::kindle::Catalog::end() const
```

## What It Does

Marks the end of the walk over the key names started by `begin`.

## Parameters

None.

## Returns

A constant iterator one past the last name.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The walk ends after the last key.

<!-- example: kindle/reference/catalog/end_1.cpp -->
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
  std::size_t count = 0;
  for (auto it = data.begin(); it != data.end(); ++it) ++count;
  std::cout << count << "\n";
  return 0;
}
```

Output

```text
2
```
<!-- /example -->

### Example 2

An empty catalog begins at its end.

<!-- example: kindle/reference/catalog/end_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog(std::vector<std::pair<std::string, Stream>>{});
  std::cout << std::boolalpha << (data.begin() == data.end()) << "\n";
  return 0;
}
```

Output

```text
true
```
<!-- /example -->

### Example 3

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/end_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << (data.begin() == data.end()) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "end: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
end: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`begin`](begin.md): the start
- [`keys`](keys.md): the names as a list

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="encode.html">
    <span class="label">Previous</span>
    <span class="title">encode</span>
  </a>
  <a class="next-link" href="eq.html">
    <span class="label">Next</span>
    <span class="title">eq</span>
  </a>
</div>
