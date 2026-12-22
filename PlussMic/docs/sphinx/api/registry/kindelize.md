<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 80d47afd3413 -->

# Registry::kindelize

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::scribble::Registry::kindelize() const
```

## What It Does

Gives the registry as a registry. It exists so the same call turns a table, a slot or a slot into its registry form and leaves a registry as it is.

## Parameters

None.

## Returns

The same `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Plain data: a registry is itself.

<!-- example: scribble/reference/registry/kindelize_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"a", Slot(pluss::make_series({1.0, 2.0}))},
  });
  const auto again = data.kindelize();
  std::cout << again << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [a]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 2       | [1, 2]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

An error: a registry declared without a value cannot be used.

<!-- example: scribble/reference/registry/kindelize_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const Registry data;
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
kindelize: Registry: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`tabelize`](tabelize.md): turn a registry into a DataFrame
- [`scribbelize`](scribbelize.md): turn it into a Registry

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="keywords.html">
    <span class="label">Previous</span>
    <span class="title">keywords</span>
  </a>
  <a class="next-link" href="kinds.html">
    <span class="label">Next</span>
    <span class="title">kinds</span>
  </a>
</div>
