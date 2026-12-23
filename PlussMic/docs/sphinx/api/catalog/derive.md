<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: d2581180fae3 -->

# Catalog::derive

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::derive(std::string_view lhs, std::string_view rhs, std::string_view op, std::string_view out_key = {}, const pluss::mic::Policy::Ragged& policy = pluss::mic::Policy::Ragged::defaults(OpClass::Elementwise)) const
```

## What It Does

Adds a key made from two keys and an operator. Use it for a quick sum, ratio or comparison without naming the streams.

## Parameters

| Parameter | Meaning |
|---|---|
| `lhs` | The left key. |
| `rhs` | The right key. |
| `op` | One of `+ - * / % == != < <= > >=`. |
| `out_key` | Name for the new key; default the two names joined by the operator. |
| `policy` | How keys of different lengths line up; the elementwise defaults. |

## Returns

A new `Catalog` with the new key added; the original is unchanged.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A new key from two keys and an operator; the name is chosen.

<!-- example: kindle/reference/catalog/derive_1.cpp -->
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
  std::cout << data.derive("v", "w", "+", "sum") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 5, 9, 12]                                    
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
sum                      | Series       | Series[float64]  | 4       | [3, 9, 15, 20]                                   
========================================================================================================================
```
<!-- /example -->

### Example 2

Without a name the key is called after the two keys and the operator.

<!-- example: kindle/reference/catalog/derive_2.cpp -->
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
  std::cout << data.derive("v", "w", "*") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, v*w]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 5, 9, 12]                                    
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
v*w                      | Series       | Series[float64]  | 4       | [2, 20, 54, 96]                                  
========================================================================================================================
```
<!-- /example -->

### Example 3

Comparison operators make a key of true and false.

<!-- example: kindle/reference/catalog/derive_3.cpp -->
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
  std::cout << data.derive("v", "w", ">", "bigger") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, bigger]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 5, 9, 12]                                    
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
bigger                   | Series       | Series[bool]     | 4       | [false, true, true, true]                        
========================================================================================================================
```
<!-- /example -->

### Example 4

Division and remainder.

<!-- example: kindle/reference/catalog/derive_4.cpp -->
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
  std::cout << data.derive("v", "w", "/", "ratio") << "\n";std::cout << data.derive("v", "w", "%", "rest") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, ratio]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 5, 9, 12]                                    
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
ratio                    | Series       | Series[float64]  | 4       | [0.5, 1.25, 1.5, 1.5]                            
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, rest]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 5, 9, 12]                                    
w                        | Series       | Series[float64]  | 4       | [2, 4, 6, 8]                                     
rest                     | Series       | Series[float64]  | 4       | [1, 1, 3, 4]                                     
========================================================================================================================
```
<!-- /example -->

### Example 5

A policy for keys of different lengths.

<!-- example: kindle/reference/catalog/derive_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"v", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"w", Stream(pluss::make_series({10.0, 20.0}))},
  });
  auto policy = pluss::kindle::RaggedPolicy::defaults(pluss::kindle::OpClass::Elementwise);
  policy.absent = pluss::kindle::RaggedAbsent::Null;
  std::cout << data.derive("v", "w", "+", "sum", policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [v, w, sum]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
v                        | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
w                        | Series       | Series[float64]  | 2       | [10, 20]                                         
sum                      | Series       | Series[float64]  | 4       | [11, 22, NULL, NULL]                             
========================================================================================================================
```
<!-- /example -->

### Example 6

An error: the operator must be one that is known.

<!-- example: kindle/reference/catalog/derive_6.cpp -->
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
  try {
    std::cout << data.derive("v", "w", "pow3") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Catalog::derive: unknown operator 'pow3' (use + - * / % == != < <= > >=)
```
<!-- /example -->

### Example 7

An error: both keys must exist.

<!-- example: kindle/reference/catalog/derive_7.cpp -->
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
  try {
    std::cout << data.derive("v", "zzz", "+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Catalog::derive: unknown key 'zzz'
```
<!-- /example -->

### Example 8

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/derive_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.derive("a", "b", "+") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "derive: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
derive: Catalog::derive: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`assign`](assign.md): add a key you built yourself
- [`add`](add.md): arithmetic on whole catalogs

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="defined.html">
    <span class="label">Previous</span>
    <span class="title">defined</span>
  </a>
  <a class="next-link" href="describe.html">
    <span class="label">Next</span>
    <span class="title">describe</span>
  </a>
</div>
