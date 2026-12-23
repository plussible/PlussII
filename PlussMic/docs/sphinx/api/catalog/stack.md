<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: fba7c55b0cb5 -->

# Catalog::stack

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::stack(std::string key_name = "feature", std::string value_name = "value") const
```

## What It Does

Puts every key end to end in a single key, so a catalog of columns becomes one long column.

## Parameters

| Parameter | Meaning |
|---|---|
| `key_name` | Name for the key that would hold the source names; default `feature`. |
| `value_name` | Name of the one key of the result; default `value`. |

## Returns

A new `Catalog` with one key.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Every key is put end to end in one key named `value`.

<!-- example: kindle/reference/catalog/stack_1.cpp -->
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
  std::cout << data.stack() << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [value]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
value                    | Series       | Series[float64]  | 8       | [1, 5, 9, ..., 8]                                
========================================================================================================================
```
<!-- /example -->

### Example 2

Name the key that holds the values.

<!-- example: kindle/reference/catalog/stack_2.cpp -->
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
  std::cout << data.stack("var", "val") << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=1
keys: [val]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
val                      | Series       | Series[float64]  | 8       | [1, 5, 9, ..., 8]                                
========================================================================================================================
```
<!-- /example -->

### Example 3

The entry labels of the result tell where each value came from.

<!-- example: kindle/reference/catalog/stack_3.cpp -->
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
  const auto stacked = data.stack();
  std::cout << stacked.labels().values() << "\n";
  return 0;
}
```

Output

```text
0  0v
1  1v
2  2v
3  3v
4  0w
5  1w
6  2w
7  3w
ptype: Note
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/stack_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog none;
  try {
    std::cout << none.stack() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "stack: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
stack: Catalog::stack: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`lengthen`](lengthen.md): keep some keys as ids
- [`unstack`](unstack.md): the opposite

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="sql.html">
    <span class="label">Previous</span>
    <span class="title">sql</span>
  </a>
  <a class="next-link" href="stamp.html">
    <span class="label">Next</span>
    <span class="title">stamp</span>
  </a>
</div>
