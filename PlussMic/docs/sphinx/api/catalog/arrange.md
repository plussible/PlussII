<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 00887fb19bc7 -->

# Catalog::arrange

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::arrange(pluss::msharp::RangeView::Of<pluss::table::DataFrame::ArrangeSpec> specs) const
pluss::kindle::Catalog pluss::kindle::Catalog::arrange(pluss::msharp::RangeView::Of<std::string_view> keys, bool ascending = true, bool nulls_last = true) const
```

## What It Does

Orders the rows by one or more keys and returns every key in the new order. Use `sort` for the same on a single key by name, or with a ragged policy.

## Parameters

| Parameter | Meaning |
|---|---|
| `specs` | One `pluss::table::DataFrame::ArrangeSpec` per ordering key: `feature` (the key), `ascending` (default true) and `nulls_last` (default true). |
| `keys` | The ordering keys, in order of importance. |
| `ascending` | True (default) puts the smallest first. |
| `nulls_last` | True (default) puts missing values last. |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

Every overload and option below appears in at least one example:

- Both overloads, with one key and with several
- Ascending and descending, missing values last and first
- An unknown key and an undefined catalog

### Example 1

Order every key by one key, smallest first.

<!-- example: kindle/reference/catalog/arrange_1.cpp -->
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
  std::cout << data.arrange({"score"}) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Tema, Ho, Accra, ..., Wa]                       
score                    | Series       | Series[float64]  | 5       | [1, 1, 3, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [20, 40, 10, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 2

Largest first.

<!-- example: kindle/reference/catalog/arrange_2.cpp -->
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
  std::cout << data.arrange({"score"}, false) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Wa, Kumasi, Accra, ..., Ho]                     
score                    | Series       | Series[float64]  | 5       | [5, 4, 3, ..., 1]                                
visits                   | Series       | Series[float64]  | 5       | [50, 30, 10, ..., 40]                            
========================================================================================================================
```
<!-- /example -->

### Example 3

Put the missing values first.

<!-- example: kindle/reference/catalog/arrange_3.cpp -->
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
  std::cout << data.arrange({"score"}, true, false) << "\n";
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
score                    | Series       | Series[float64]  | 4       | [NULL, 2, 3, 4]                                  
visits                   | Series       | Series[float64]  | 4       | [20, 40, 10, 30]                                 
========================================================================================================================
```
<!-- /example -->

### Example 4

Two keys, the second breaks ties of the first.

<!-- example: kindle/reference/catalog/arrange_4.cpp -->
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
  const std::vector<pluss::table::DataFrame::ArrangeSpec> specs = {{"score", true, true}, {"visits", false, true}};
  std::cout << data.arrange(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Ho, Tema, Accra, ..., Wa]                       
score                    | Series       | Series[float64]  | 5       | [1, 1, 3, ..., 5]                                
visits                   | Series       | Series[float64]  | 5       | [40, 20, 10, ..., 50]                            
========================================================================================================================
```
<!-- /example -->

### Example 5

A different direction for each key, written in the spec.

<!-- example: kindle/reference/catalog/arrange_5.cpp -->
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
  const std::vector<pluss::table::DataFrame::ArrangeSpec> specs = {{"city", false, true}};
  std::cout << data.arrange(specs) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [city, score, visits]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 5       | [Wa, Tema, Kumasi, ..., Accra]                   
score                    | Series       | Series[float64]  | 5       | [5, 1, 4, ..., 3]                                
visits                   | Series       | Series[float64]  | 5       | [50, 20, 30, ..., 10]                            
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the key must exist.

<!-- example: kindle/reference/catalog/arrange_6.cpp -->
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
    std::cout << data.arrange({"height"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Catalog::arrange: unknown key 'height'
```
<!-- /example -->

### Example 7

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/arrange_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.arrange({"score"}) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "arrange: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
arrange: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`sort`](sort.md): a builder for orders with a ragged policy
- [`top`](top.md): the largest rows
- [`bottom`](bottom.md): the smallest rows

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="any.html">
    <span class="label">Previous</span>
    <span class="title">any</span>
  </a>
  <a class="next-link" href="assign.html">
    <span class="label">Next</span>
    <span class="title">assign</span>
  </a>
</div>
