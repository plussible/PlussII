<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 5125534bd970 -->

# Catalog::combine

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
pluss::kindle::Catalog pluss::kindle::Catalog::combine(const pluss::kindle::Catalog& other) const
pluss::kindle::Catalog pluss::kindle::Catalog::combine(const pluss::kindle::Catalog& other, const pluss::table::DataFrame::CombineSpec& spec) const
```

## What It Does

Combines two catalogs key by key: this catalog's keys, then the other's, with a suffix on a clashing name.

## Parameters

| Parameter | Meaning |
|---|---|
| `other` | The catalog to combine with. |
| `spec` | `op` (what is combined, default the keys), `collision_suffix` (default `_right`), `overwrite` (default true) and `cases` (which entries are kept, default every one). |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Side by side: the other catalog's keys follow; a clashing name gets the suffix.

<!-- example: kindle/reference/catalog/combine_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  std::cout << people.combine(more) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, id_right]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
id_right                 | Series       | Series[float64]  | 4       | [9, 9, 9, 9]                                     
========================================================================================================================
```
<!-- /example -->

### Example 2

Choose the suffix and the way through a spec.

<!-- example: kindle/reference/catalog/combine_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  pluss::table::DataFrame::CombineSpec spec;
  spec.collision_suffix = "_new";
  std::cout << people.combine(more, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, id_new]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
id_new                   | Series       | Series[float64]  | 4       | [9, 9, 9, 9]                                     
========================================================================================================================
```
<!-- /example -->

### Example 3

A different way of combining through the spec.

<!-- example: kindle/reference/catalog/combine_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto more = Catalog({
      {"id", Stream(pluss::make_series({9.0, 9.0, 9.0, 9.0}))},
  });
  pluss::table::DataFrame::CombineSpec spec;
  spec.op = pluss::table::DataFrame::CombineOp::Features;
  spec.overwrite = false;
  std::cout << people.combine(more, spec) << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=3
keys: [id, city, id_right]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[float64]  | 4       | [1, 2, 3, 4]                                     
city                     | Note         | Note             | 4       | [Accra, Tema, Ho, Wa]                            
id_right                 | Series       | Series[float64]  | 4       | [9, 9, 9, 9]                                     
========================================================================================================================
```
<!-- /example -->

### Example 4

An error: a catalog declared without a value cannot be used.

<!-- example: kindle/reference/catalog/combine_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto people = Catalog({
      {"id", Stream(pluss::make_series({1.0, 2.0, 3.0, 4.0}))},
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
  });
  const auto scores = Catalog({
      {"id", Stream(pluss::make_series({2.0, 3.0, 5.0}))},
      {"score", Stream(pluss::make_series({20.0, 30.0, 50.0}))},
  });
  Catalog none;
  try {
    std::cout << none.combine(none) << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "combine: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
combine: Catalog::join: undefined handle. It has no value: it was declared without one, or its value was moved to another variable. Give it a value (from a constructor or a function that returns one) before using it.
```
<!-- /example -->

## See Also

- [`join`](join.md): match rows on keys
- [`update`](update.md): overwrite values

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="clip.html">
    <span class="label">Previous</span>
    <span class="title">clip</span>
  </a>
  <a class="next-link" href="compare.html">
    <span class="label">Next</span>
    <span class="title">compare</span>
  </a>
</div>
