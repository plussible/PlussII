<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 742a382da7a7 -->

# Catalog::transpose

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::transpose() const
```

## What It Does

Turns the rows into keys and the keys into rows. All keys must hold the same kind of value, so that each new key does too.

## Parameters

None.

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the keys hold different kinds, and when the catalog was declared without a value.

## Practical Examples

### Example 1

Rows become keys and keys become rows.

<!-- example: kindle/reference/catalog/transpose_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Stream(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [0, 1, 2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
0                        | Series       | Series[float64]  | 2       | [1, 4]                                           
1                        | Series       | Series[float64]  | 2       | [2, 5]                                           
2                        | Series       | Series[float64]  | 2       | [3, 6]                                           
========================================================================================================================
```
<!-- /example -->

### Example 2

Transposing twice gives the original back.

<!-- example: kindle/reference/catalog/transpose_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"a", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
      {"b", Stream(pluss::make_series({4.0, 5.0, 6.0}))},
  });
  std::cout << data.transpose().transpose() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [a, b]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
a                        | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
b                        | Series       | Series[float64]  | 3       | [4, 5, 6]                                        
========================================================================================================================
```
<!-- /example -->

### Example 3

An error: every key must hold the same kind.

<!-- example: kindle/reference/catalog/transpose_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Kumasi", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0, 50.0}))},
  });
  try {
    std::cout << data.transpose() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transpose: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transpose: Catalog::transpose: key 'score' holds a different kind than 'city'; a transposed key would mix kinds (a Registry holds mixed kinds)
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/transpose_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.transpose() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "transpose: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
transpose: Catalog::transpose: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`stack`](stack.md): turn keys into one long key
- [`unstack`](unstack.md): the reverse

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="transform.html">
    <span class="label">Previous</span>
    <span class="title">transform</span>
  </a>
  <a class="next-link" href="truediv.html">
    <span class="label">Next</span>
    <span class="title">truediv</span>
  </a>
</div>
