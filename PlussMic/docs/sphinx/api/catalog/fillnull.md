<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 3b90e7494017 -->

# Catalog::fillnull

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
} pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(double value) const
pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(T value) const
pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(const pluss::mic::FillValue& value) const  value.dispatch([&](const auto& v)  fillnull(v); }); } pluss::kindle::Catalog fillnull(std::string_view value) const
pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(const char* value) const  fillnull(std::string_view{value != nullptr ? value : ""})
} pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(const pluss::Timeline& value) const
pluss::kindle::Catalog pluss::kindle::Catalog::fillnull(const pluss::Duration& value) const
```

## What It Does

Replaces every missing value with a number, a text, a duration or a timeline value; the type that fits each key is the one used.

## Parameters

| Parameter | Meaning |
|---|---|
| `value` | What goes into a missing slot: a number (any numeric type), text, `pluss::Duration`, `pluss::Timeline` or `pluss::mic::FillValue`. A key of another type is left as it is. |

## Returns

A new `Catalog` with the missing values filled. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Fill missing numbers with a number.

<!-- example: kindle/reference/catalog/fillnull_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.fillnull(0.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 0, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 2

A whole number fills the same way.

<!-- example: kindle/reference/catalog/fillnull_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.fillnull(7) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, 7, 4, 2]                                     
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 3

A text fill leaves number keys, and text keys with nothing missing, as they are.

<!-- example: kindle/reference/catalog/fillnull_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto base = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto data = base.fillnull("none");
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
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

A fill value built from a number, as other calls take it.

<!-- example: kindle/reference/catalog/fillnull_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}), pluss::make_series({true, false, true, true}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << data.fillnull(pluss::mic::FillValue(-1)) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
score                    | Series       | Series[float64]  | 4       | [3, -1, 4, 2]                                    
visits                   | Series       | Series[float64]  | 4       | [10, 20, 30, 40]                                 
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/fillnull_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.fillnull(0.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "fillnull: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
fillnull: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`fillnull_`](fillnull_.md): fill in place
- [`dropnull`](dropnull.md): drop instead
- [`ffill`](ffill.md): carry the last value forward

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="fillneginf.html">
    <span class="label">Previous</span>
    <span class="title">fillneginf</span>
  </a>
  <a class="next-link" href="fillnull_.html">
    <span class="label">Next</span>
    <span class="title">fillnull_</span>
  </a>
</div>
