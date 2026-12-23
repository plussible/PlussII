<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 9165f397ba4f -->

# Catalog::fillnull_

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog& pluss::kindle::Catalog::fillnull_(double value)
pluss::kindle::Catalog& pluss::kindle::Catalog::fillnull_(T value)
pluss::kindle::Catalog& pluss::kindle::Catalog::fillnull_(const pluss::mic::FillValue& value)  value.dispatch([&](const auto& v) -> pluss::kindle::Catalog&  fillnull_(v); }); } pluss::kindle::Catalog& fillnull_(std::string_view value)
pluss::kindle::Catalog& pluss::kindle::Catalog::fillnull_(const char* value)  fillnull_(std::string_view{value != nullptr ? value : ""}); } pluss::kindle::Catalog& fillnull_(const pluss::Timeline& value)
pluss::kindle::Catalog& pluss::kindle::Catalog::fillnull_(const pluss::Duration& value)
```

## What It Does

Replaces every missing value in place, like `fillnull` but changing this catalog and returning it.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number, text, `pluss::Duration`, `pluss::Timeline` or `pluss::mic::FillValue`. |

## Returns

A reference to this catalog.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Fill in place; the catalog itself changes.

<!-- example: kindle/reference/catalog/fillnull__1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(0.0);
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 0, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

The call returns the catalog, so it chains.

<!-- example: kindle/reference/catalog/fillnull__2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(1).fillnull_(2);
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 1, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

A text fill leaves a number key as it is.

<!-- example: kindle/reference/catalog/fillnull__3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({{"city", Stream(pluss::make_note({"Accra", "Tema"}))}});
  data.fillnull_("none");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
========================================================================================================================
```
<!-- /example -->

### Example 4

A fill value.

<!-- example: kindle/reference/catalog/fillnull__4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
  });
  data.fillnull_(pluss::mic::FillValue(9));
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 9, 4, 2]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be filled.

<!-- example: kindle/reference/catalog/fillnull__5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  try {
    std::cout << data.fillnull_(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull_: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull_: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull`](fillnull.md): a new catalog instead

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillnull.html">
    <span class="label">Previous</span>
    <span class="title">fillnull</span>
  </a>
  <a class="next-link" href="fillposinf.html">
    <span class="label">Next</span>
    <span class="title">fillposinf</span>
  </a>
</div>
