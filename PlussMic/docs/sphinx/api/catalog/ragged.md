<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f6bb84637759 -->

# Catalog::ragged

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::ragged(const pluss::mic::Policy::Ragged& policy) const
pluss::kindle::Catalog pluss::kindle::Catalog::ragged(std::nullopt_t) const; std::optional<pluss::mic::Policy::Ragged> ragged() const
```

## What It Does

Reads, sets or clears the ragged policy a catalog carries. A carried policy is used by operations on keys of different lengths unless one is passed to the call.

## Parameters

| Parameter | Meaning |
|---|---|
| `policy` | The policy to carry. |
| `nullopt` | Clears the carried policy. |

## Returns

With no argument, an optional policy. With a policy or `std::nullopt`, a new `Catalog` that carries it or none.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A catalog starts with no ragged policy of its own.

<!-- example: kindle/reference/catalog/ragged_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  std::cout << data.ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 2

Set one; it is carried by the catalog and the results made from it.

<!-- example: kindle/reference/catalog/ragged_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  const auto carried = data.ragged(policy);
  std::cout << carried.ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
1
```
<!-- /example -->

### Example 3

Remove it again.

<!-- example: kindle/reference/catalog/ragged_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 5.0, 9.0, 12.0}))},
      {"w", Stream(pluss::make_series({2.0, 4.0, 6.0, 8.0}))},
  });
  const auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  const auto carried = data.ragged(policy);
  std::cout << carried.ragged(std::nullopt).ragged().has_value() << "\n";
  return 0;
}
```

Output

```text
0
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ragged_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.ragged().has_value() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ragged: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ragged: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`add`](add.md): an operation that uses it
- [`derive`](derive.md): another

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="radd.html">
    <span class="label">Previous</span>
    <span class="title">radd</span>
  </a>
  <a class="next-link" href="rand.html">
    <span class="label">Next</span>
    <span class="title">rand</span>
  </a>
</div>
