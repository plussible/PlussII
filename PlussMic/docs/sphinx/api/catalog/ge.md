<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 1207397b145f -->

# Catalog::ge

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::ge(double other) const
pluss::kindle::Catalog pluss::kindle::Catalog::ge(std::string_view other) const
pluss::kindle::Catalog pluss::kindle::Catalog::ge(const char* other) const  ge(std::string_view{other != nullptr ? other : ""}); } pluss::kindle::Catalog le(double other) const
pluss::kindle::Catalog pluss::kindle::Catalog::ge(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::ge(const pluss::kindle::Catalog& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

Compares every value with a number, a piece of text or the matching entry of another catalog, and gives true or false for each. The result has the same keys and lengths as the catalog.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A number, a piece of text, or a catalog. |
| `policy` | How a ragged catalog is lined up with the other, as for the arithmetic methods. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the policy cannot be applied to the lengths given (`Exact` with unequal lengths, for example), and when either catalog was declared without a value. A text key compared with a number, or a number key with text, gives false.

## Practical Examples

### Example 1

Which values are at least a number.

<!-- example: kindle/reference/catalog/ge_1.cpp -->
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
  std::cout << data.ge(3.0) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, false, true, false]                       
visits                   | Series       | Series[bool]     | 4       | [true, true, true, true]                         
========================================================================================================================
```
<!-- /example -->

### Example 2

Compare with another catalog, entry by entry.

<!-- example: kindle/reference/catalog/ge_2.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
  });
  std::cout << data.ge(other) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, true, true, true]                         
visits                   | Series       | Series[bool]     | 4       | [true, true, true, true]                         
========================================================================================================================
```
<!-- /example -->

### Example 3

Text keys compare with text.

<!-- example: kindle/reference/catalog/ge_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.ge("Ho") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, rank]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[bool]     | 3       | [false, true, true]                              
rank                     | Series       | Series[bool]     | 3       | [false, false, false]                            
========================================================================================================================
```
<!-- /example -->

### Example 4

A shorter catalog: a policy says what the missing entries become.

<!-- example: kindle/reference/catalog/ge_4.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << data.ge(other, policy) << "\n";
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
score                    | Series       | Series[bool]     | 4       | [true, true, true, NULL]                         
visits                   | Series       | Series[bool]     | 4       | [true, true, true, NULL]                         
========================================================================================================================
```
<!-- /example -->

### Example 5

A missing value gives a missing answer, never true or false.

<!-- example: kindle/reference/catalog/ge_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0}), pluss::make_series({true, false, true}))},
  });
  std::cout << data.ge(3.0) << "\n";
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
score                    | Series       | Series[bool]     | 3       | [true, NULL, true]                               
========================================================================================================================
```
<!-- /example -->

### Example 6

A text key compared with a number gives false everywhere, never an error.

<!-- example: kindle/reference/catalog/ge_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho"}))},
      {"rank", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  std::cout << data.ge(2.0) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, rank]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Series       | Series[bool]     | 3       | [false, false, false]                            
rank                     | Series       | Series[bool]     | 3       | [false, true, true]                              
========================================================================================================================
```
<!-- /example -->

### Example 7

An error: with `Exact`, catalogs of different lengths are refused.

<!-- example: kindle/reference/catalog/ge_7.cpp -->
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
  const auto other = Catalog({
      {"score", Stream(pluss::make_series({1.0, 1.0, 1.0}))},
      {"visits", Stream(pluss::make_series({1.0, 2.0, 3.0}))},
  });
  pluss::mic::Policy::Ragged policy;
  policy.domain = pluss::mic::Policy::Domain::Exact;
  try {
    std::cout << data.ge(other, policy) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: Catalog::ge: the streams have different lengths (4 and 3)
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/ge_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.ge(3.0) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "ge: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
ge: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`eq`](eq.md): the other comparisons
- [`ne`](ne.md): the other comparisons
- [`lt`](lt.md): the other comparisons

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="from_json.html">
    <span class="label">Previous</span>
    <span class="title">from_json</span>
  </a>
  <a class="next-link" href="get.html">
    <span class="label">Next</span>
    <span class="title">get</span>
  </a>
</div>
