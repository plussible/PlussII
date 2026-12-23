<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 703e6d3f5cd9 -->

# Catalog::pivot_table

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::pivot_table(std::string_view label_key, std::string_view key_key, std::string_view value_key, pluss::table::DataFrame::GroupOp op = pluss::table::DataFrame::GroupOp::Mean, bool dropnull_keys = true) const
```

## What It Does

Like `pivot`, but a pair of row value and key value may repeat: the values of the pair are combined with an operation.

## Parameters

| Parameter | Meaning |
|---|---|
| `label_key` | The key whose values become the row labels. |
| `key_key` | The key whose values become the new keys. |
| `value_key` | The key that fills the cells. |
| `op` | How repeated values are combined: `Count`, `Ndistinct`, `Sum`, `Mean` (default), `Median`, `Min`, `Max`, `Std`, `Var` or `Mode`. |
| `dropnull_keys` | True (default) leaves out rows whose label or key value is missing. |

## Returns

A new `Catalog`, labelled by the row values.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

A repeated pair is averaged by default. A cell no row feeds is left out of its key: `q2` has one entry, labelled S.

<!-- example: kindle/reference/catalog/pivot_table_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt") << "\n";const auto wide = sales.pivot_table("region", "q", "amt");
  std::cout << wide.get("q2")->label().value() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [15, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================

0  S
ptype: Note
```
<!-- /example -->

### Example 2

`Sum` adds them.

<!-- example: kindle/reference/catalog/pivot_table_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Sum) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [30, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================
```
<!-- /example -->

### Example 3

`Count` counts them.

<!-- example: kindle/reference/catalog/pivot_table_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Count) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[int64]    | 2       | [2, 1]                                           
q2                       | Series       | Series[int64]    | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 4

`Max` takes the largest.

<!-- example: kindle/reference/catalog/pivot_table_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Max) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [20, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================
```
<!-- /example -->

### Example 5

`Min` takes the smallest.

<!-- example: kindle/reference/catalog/pivot_table_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Min) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [10, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================
```
<!-- /example -->

### Example 6

`Median` takes the middle value.

<!-- example: kindle/reference/catalog/pivot_table_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Median) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [15, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================
```
<!-- /example -->

### Example 7

`Ndistinct` counts distinct values.

<!-- example: kindle/reference/catalog/pivot_table_7.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Ndistinct) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[int64]    | 2       | [2, 1]                                           
q2                       | Series       | Series[int64]    | 1       | [1]                                              
========================================================================================================================
```
<!-- /example -->

### Example 8

`Std` and `Var` give the spread.

<!-- example: kindle/reference/catalog/pivot_table_8.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Std) << "\n";std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Var) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [7.07106781187, NaN]                             
q2                       | Series       | Series[float64]  | 1       | [NaN]                                            
========================================================================================================================

========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [50, NaN]                                        
q2                       | Series       | Series[float64]  | 1       | [NaN]                                            
========================================================================================================================
```
<!-- /example -->

### Example 9

`Mode` takes the most common value.

<!-- example: kindle/reference/catalog/pivot_table_9.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  std::cout << sales.pivot_table("region", "q", "amt", pluss::table::GroupOp::Mode) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [q1, q2]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
q1                       | Series       | Series[float64]  | 2       | [10, 30]                                         
q2                       | Series       | Series[float64]  | 1       | [40]                                             
========================================================================================================================
```
<!-- /example -->

### Example 10

An error: a key must exist.

<!-- example: kindle/reference/catalog/pivot_table_10.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto sales = Catalog({
      {"region", Stream(pluss::make_note({"N", "N", "S", "S"}))},
      {"q", Stream(pluss::make_note({"q1", "q1", "q1", "q2"}))},
      {"amt", Stream(pluss::make_series({10.0, 20.0, 30.0, 40.0}))},
  });
  try {
    std::cout << sales.pivot_table("region", "zzz", "amt") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot_table: Catalog::pivot_table: unknown key 'zzz'
```
<!-- /example -->

### Example 11

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/pivot_table_11.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.pivot_table("a", "b", "c") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "pivot_table: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
pivot_table: Catalog::pivot_table: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`pivot`](pivot.md): one value for each pair
- [`group`](group.md): combine without spreading

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="pivot.html">
    <span class="label">Previous</span>
    <span class="title">pivot</span>
  </a>
  <a class="next-link" href="place.html">
    <span class="label">Next</span>
    <span class="title">place</span>
  </a>
</div>
