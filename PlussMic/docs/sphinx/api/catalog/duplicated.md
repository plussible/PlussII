<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 41a59d655e65 -->

# Catalog::duplicated

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Stream pluss::kindle::Catalog::duplicated(bool keep_first = true, bool keep_last = false) const
```

## What It Does

Marks, for every row, whether it repeats another row. The result has one true or false for each row.

## Parameters

| Parameter | Meaning |
|---|---|
| `keep_first` | True (default): the first of each set is not marked. |
| `keep_last` | True: the last of each set is not marked. Both false marks every member of a set with more than one row. |

## Returns

A `Stream` of true and false, one for each row.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Which rows repeat an earlier one.

<!-- example: kindle/reference/catalog/duplicated_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  true
3  false
4  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 2

Mark the earlier ones instead.

<!-- example: kindle/reference/catalog/duplicated_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated(false, true) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  false
3  false
4  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 3

Mark every member of a set of equal rows.

<!-- example: kindle/reference/catalog/duplicated_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  std::cout << data.duplicated(false, false) << "\n";
  return 0;
}
```

Output

```text
0  true
1  true
2  true
3  false
4  true
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 4

Use the result to choose rows.

<!-- example: kindle/reference/catalog/duplicated_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Accra", "Ho", "Tema"}))},
      {"score", Stream(pluss::make_series({1.0, 2.0, 1.0, 3.0, 2.0}))},
  });
  const auto flags = data.duplicated();
  std::cout << data.filter(flags.as_series().logical_not()) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [city, score]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
city                     | Note         | Note             | 3       | [Accra, Tema, Ho]                                
score                    | Series       | Series[float64]  | 3       | [1, 2, 3]                                        
========================================================================================================================
```
<!-- /example -->

### Example 5

A ragged catalog.

<!-- example: kindle/reference/catalog/duplicated_5.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 1.0, 5.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0, 30.0}))},
  });
  std::cout << data.duplicated() << "\n";
  return 0;
}
```

Output

```text
0  false
1  false
2  false
3  false
4  false
Name: duplicated, ptype: Series
```
<!-- /example -->

### Example 6

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/duplicated_6.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const Catalog data;
  try {
    std::cout << data.duplicated() << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "duplicated: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
duplicated: Catalog: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`drop_duplicates`](drop_duplicates.md): remove them
- [`repeated`](repeated.md): mark every member

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="dtypes.html">
    <span class="label">Previous</span>
    <span class="title">dtypes</span>
  </a>
  <a class="next-link" href="empty.html">
    <span class="label">Next</span>
    <span class="title">empty</span>
  </a>
</div>
