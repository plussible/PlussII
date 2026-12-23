<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 55d2c9e20637 -->

# Catalog::update

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::update(const pluss::kindle::Catalog& other, bool overwrite = true) const
```

## What It Does

Replaces values of this catalog with values from another where the key and the entry match.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The catalog the values come from. |
| `overwrite` | True (default) replaces every matching value; false only fills missing values. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Values from the other catalog replace this one's at matching keys and positions.

<!-- example: kindle/reference/catalog/update_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.update(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [9, 9, 9, 9]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

With `overwrite` false only missing values are filled.

<!-- example: kindle/reference/catalog/update_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}), pluss::make_series({true, false, true, true}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.update(more, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [id]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 9, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

Keys the other catalog lacks are unchanged.

<!-- example: kindle/reference/catalog/update_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0}))},
  });
  std::cout << people.update(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [9, 9, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

Keys only the other catalog has are ignored.

<!-- example: kindle/reference/catalog/update_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"score", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << people.update(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/update_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    std::cout << none.update(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "update: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
update: Catalog::update: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`combine`](combine.md): add keys
- [`put`](put.md): write where a flag is true

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="unstack.html">
    <span class="label">Previous</span>
    <span class="title">unstack</span>
  </a>
  <a class="next-link" href="var.html">
    <span class="label">Next</span>
    <span class="title">var</span>
  </a>
</div>
