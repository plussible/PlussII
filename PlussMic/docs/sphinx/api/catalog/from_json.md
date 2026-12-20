<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 43067c36529a -->

# Catalog::from_json

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
static pluss::kindle::Catalog pluss::kindle::Catalog::from_json(std::string_view json_text)
```

## What It Does

Builds a catalog from JSON text holding a list of records, the form `save_json` writes.

## Parameters

| Parameter | Meaning |
|---|---|
| `json_text` | A JSON list of records (objects with the same fields). |

## Returns

A new `Catalog`.

## Errors

Raises `pluss::Error` when the catalog was declared without a value.

## Practical Examples

### Example 1

Records become keys: each field is one key, each record one entry.

<!-- example: kindle/reference/catalog/from_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const auto data = Catalog::from_json(R"([{"id": 1, "city": "Accra"}, {"id": 2, "city": "Tema"}])");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[int64]    | 2       | [1, 2]                                           
city                     | Note         | Note             | 2       | [Accra, Tema]                                    
========================================================================================================================
```
<!-- /example -->

### Example 2

A field a record lacks is missing for that record.

<!-- example: kindle/reference/catalog/from_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const auto data = Catalog::from_json(R"([{"id": 1, "city": "Accra"}, {"id": 2}])");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
kindle::Catalog  keys=2
keys: [id, city]
------------------------------------------------------------------------------------------------------------------------
key                      | kind         | dtype            | cs      | preview                                          
------------------------------------------------------------------------------------------------------------------------
id                       | Series       | Series[int64]    | 2       | [1, 2]                                           
city                     | Note         | Note             | 2       | [Accra, NULL]                                    
========================================================================================================================
```
<!-- /example -->

### Example 3

Number fields become numbers, text fields text.

<!-- example: kindle/reference/catalog/from_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  const auto data = Catalog::from_json(R"([{"id": 1, "price": 2.5, "city": "Accra"}])");
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
   id  Series<int64>
price  Series<float64>
 city  Note<utf8>
ptype: Note
```
<!-- /example -->

### Example 4

An error: the text must be JSON.

<!-- example: kindle/reference/catalog/from_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  try {
    std::cout << Catalog::from_json("not json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_json: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_json: Catalog::from_json: invalid keyword
```
<!-- /example -->

## See Also

- [`load_json`](load_json.md): read a file
- [`to_json`](to_json.md): describe a catalog as JSON

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="freq.html">
    <span class="label">Previous</span>
    <span class="title">freq</span>
  </a>
  <a class="next-link" href="ge.html">
    <span class="label">Next</span>
    <span class="title">ge</span>
  </a>
</div>
