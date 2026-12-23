<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: c55a78409a89 -->

# Catalog::land

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::land(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::land(const pluss::kindle::Catalog& other, const pluss::mic::Policy::Ragged& policy) const
```

## What It Does

Gives true where both are true, entry by entry, for every key. Both catalogs hold true and false, as the comparison methods give.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | A catalog of true and false; its keys are paired with this one's by name. |
| `policy` | How a ragged catalog is lined up with the other, as for [`Catalog::add`](add.md). |

## Returns

A new `Catalog`. The original is unchanged.

## Errors

Raises `pluss::Error` when a paired key does not hold true and false, when the policy cannot be applied to the lengths given, and when either catalog was declared without a value. Keys only one side has are kept as they are.

## Practical Examples

### Example 1

True where both are true.

<!-- example: kindle/reference/catalog/land_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0, 0.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.land(b) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[bool]     | 4       | [true, false, false, false]                      
========================================================================================================================
```
<!-- /example -->

### Example 2

A shorter catalog: a policy sets what the absent entries become.

<!-- example: kindle/reference/catalog/land_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  pluss::mic::Policy::Ragged policy;
  policy.absent = pluss::mic::Policy::Absent::Null;
  std::cout << a.land(b, policy) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[bool]     | 4       | [true, false, NULL, NULL]                        
========================================================================================================================
```
<!-- /example -->

### Example 3

A missing value gives a missing answer.

<!-- example: kindle/reference/catalog/land_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0, 1.0}), pluss::make_series({true, false, true}))},
  });
  const auto other = Catalog({
      {"x", Stream(pluss::make_series({1.0, 1.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.land(b) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [x]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[bool]     | 3       | [true, NULL, false]                              
========================================================================================================================
```
<!-- /example -->

### Example 4

A key only one side has is kept as it is.

<!-- example: kindle/reference/catalog/land_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0}))},
  });
  const auto other = Catalog({
      {"y", Stream(pluss::make_series({1.0, 0.0}))},
  });
  const auto a = data.gt(0.5);
  const auto b = other.gt(0.5);
  std::cout << a.land(b) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [x, y]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
x                        | Series       | Series[bool]     | 2       | [true, false]                                    
y                        | Series       | Series[bool]     | 2       | [true, false]                                    
========================================================================================================================
```
<!-- /example -->

### Example 5

An error: the keys must hold true and false.

<!-- example: kindle/reference/catalog/land_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"x", Stream(pluss::make_series({1.0, 0.0}))},
  });
  try {
    std::cout << data.land(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
land: Catalog::land(Catalog): operation requires a Bool Series payload
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/land_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.land(data) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "land: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
land: Catalog::land: undefined catalog. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`lor`](lor.md): the other logic methods

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="labels.html">
    <span class="label">Previous</span>
    <span class="title">labels</span>
  </a>
  <a class="next-link" href="le.html">
    <span class="label">Next</span>
    <span class="title">le</span>
  </a>
</div>
