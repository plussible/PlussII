<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 55eed3954cb5 -->

# Catalog::nt

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
CatalogNoteAccessor pluss::kindle::Catalog::nt() const
```

## What It Does

Starts text processing: trimming, case, length, splitting, matching and replacing, applied to every key. Every key must hold text; select the text keys first with `keys` on a mixed catalog. The methods of the accessor are listed in its own reference.

## Parameters

None.

## Returns

A `CatalogNoteAccessor`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Text methods work on every key, which must hold text.

<!-- example: kindle/reference/catalog/nt_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Stream(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().strip() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, zone]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, tema, Ho]                                
zone                     | Note         | Note             | 3       | [South, South, North]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

Upper case.

<!-- example: kindle/reference/catalog/nt_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Stream(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().upper() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, zone]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [ ACCRA , TEMA, HO]                              
zone                     | Note         | Note             | 3       | [SOUTH, SOUTH, NORTH]                            
========================================================================================================================
```
<!-- /example -->

### Example 3

Pick the text keys first when the catalog is mixed.

<!-- example: kindle/reference/catalog/nt_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  std::cout << data.keys({"city"}).nt().upper() << "\n";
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
city                     | Note         | Note             | 2       | [ ACCRA , TEMA]                                  
========================================================================================================================
```
<!-- /example -->

### Example 4

Length of each entry.

<!-- example: kindle/reference/catalog/nt_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema", "Ho"}))},
      {"zone", Stream(pluss::make_note({"South", "South", "North"}))},
  });
  std::cout << data.nt().length() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, zone]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[int64]    | 3       | [7, 4, 2]                                        
zone                     | Series       | Series[int64]    | 3       | [5, 5, 5]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: a key that is not text.

<!-- example: kindle/reference/catalog/nt_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({" Accra ", "tema"}))},
      {"v", Stream(pluss::make_series({1.0, 2.0}))},
  });
  try {
    std::cout << data.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Catalog::upper: expected Note payload
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/nt_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.nt().upper() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "nt: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
nt: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`keys`](keys.md): select keys
- [`clean`](clean.md): tidy a text key
- [`keyaxis`](keyaxis.md): select the text keys by kind

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="notnull.html">
    <span class="label">Previous</span>
    <span class="title">notnull</span>
  </a>
  <a class="next-link" href="observe.html">
    <span class="label">Next</span>
    <span class="title">observe</span>
  </a>
</div>
