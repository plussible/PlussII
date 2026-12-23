<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 2fc4aa8e3306 -->

# Catalog::factor

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::factor(std::string_view key, bool ordered = false, bool sort_levels = false) const
```

## What It Does

Splits a key into value numbers (`codes`) and the list of distinct values (`levels`).

## Parameters

| Parameter | Meaning |
|---|---|
| `key` | The key to split. |
| `ordered` | True marks the values as ordered; default false. |
| `sort_levels` | True lists the values sorted; false (default) in first-seen order. |

## Returns

A new `Catalog` with the keys `codes` and `levels`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

The key as value numbers and the list of values.

<!-- example: kindle/reference/catalog/factor_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.factor("q") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [codes, levels]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
codes                    | Series       | Series[int64]    | 4       | [0, 1, 0, 1]                                     
levels                   | Note         | Note             | 2       | [q1, q2]                                         
========================================================================================================================
```
<!-- /example -->

### Example 2

`sort_levels` lists the values in sorted order.

<!-- example: kindle/reference/catalog/factor_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"q", Stream(pluss::make_note({"b", "a", "b"}))},
  });
  std::cout << sales.factor("q", false, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [codes, levels]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
codes                    | Series       | Series[int64]    | 3       | [1, 0, 1]                                        
levels                   | Note         | Note             | 2       | [a, b]                                           
========================================================================================================================
```
<!-- /example -->

### Example 3

`ordered` marks the values as having an order; the output shows the same codes and levels.

<!-- example: kindle/reference/catalog/factor_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.factor("q", true, true) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [codes, levels]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
codes                    | Series       | Series[int64]    | 4       | [0, 1, 0, 1]                                     
levels                   | Note         | Note             | 2       | [q1, q2]                                         
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: the key must exist.

<!-- example: kindle/reference/catalog/factor_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q2", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.factor("zzz") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
factor: Catalog::factor: unknown key 'zzz'
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/factor_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.factor("q") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "factor: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
factor: Catalog::factor: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`encode`](encode.md): encode in place
- [`distinct`](distinct.md): the distinct values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="extend.html">
    <span class="label">Previous</span>
    <span class="title">extend</span>
  </a>
  <a class="next-link" href="featurize.html">
    <span class="label">Next</span>
    <span class="title">featurize</span>
  </a>
</div>
