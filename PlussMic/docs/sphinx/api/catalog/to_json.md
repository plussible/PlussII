<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1d063783034 -->

# Catalog::to_json

[Back to Catalog API Reference](../../catalog_api_reference)

## Signature

```cpp
std::string pluss::kindle::Catalog::to_json() const
```

## What It Does

Describes the catalog as JSON text: its type, the number of keys and entries, the key names and each key's kind, type and values. It is a description for reading and logging; to write data that can be loaded again use `save_json`.

## Parameters

None.

## Returns

The JSON text.

## Errors

Never raises: a catalog without a value gives `{ "_type": "Catalog", "defined": false }`.

## Practical Examples

### Example 1

A catalog as a description in JSON: its type, sizes, key names and the values of each key.

<!-- example: kindle/reference/catalog/to_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"city", Stream(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Catalog",
  "defined": true,
  "nkeys": 2,
  "nrecords": 4,
  "keys": [
    "city",
    "score"
  ],
  "streams": [
    {
      "key": "city",
      "value": {
  "_type": "Stream",
  "defined": true,
  "kind": "Note",
  "dtype": "Note",
  "size": 4,
  "values": [
    "Accra",
    "Tema",
    "Ho",
    "Wa"
  ]
}
    },
    {
      "key": "score",
      "value": {
  "_type": "Stream",
  "defined": true,
  "kind": "Series",
  "dtype": "Series[float64]",
  "size": 4,
  "values": [
    3,
    1,
    4,
    2
  ]
}
    }
  ]
}
```
<!-- /example -->

### Example 2

Keys of different lengths report the shortest and longest instead of one count.

<!-- example: kindle/reference/catalog/to_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;
using pluss::kindle::Stream;

int main() {
  const auto data = Catalog({
      {"score", Stream(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Stream(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Catalog",
  "defined": true,
  "nkeys": 2,
  "nrecords": null,
  "min_records": 2,
  "max_records": 4,
  "keys": [
    "score",
    "visits"
  ],
  "streams": [
    {
      "key": "score",
      "value": {
  "_type": "Stream",
  "defined": true,
  "kind": "Series",
  "dtype": "Series[float64]",
  "size": 4,
  "values": [
    3,
    1,
    4,
    2
  ]
}
    },
    {
      "key": "visits",
      "value": {
  "_type": "Stream",
  "defined": true,
  "kind": "Series",
  "dtype": "Series[float64]",
  "size": 2,
  "values": [
    10,
    20
  ]
}
    }
  ]
}
```
<!-- /example -->

### Example 3

A catalog without a value.

<!-- example: kindle/reference/catalog/to_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::kindle::Catalog;

int main() {
  Catalog data;
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Catalog", "defined": false }
```
<!-- /example -->

## See Also

- [`from_json`](from_json.md): build a catalog from records
- [`save_json`](save_json.md): write records to a file

<div class="pluss-inline-prev-next">
  <a class="prev-link" href="tl.html">
    <span class="label">Previous</span>
    <span class="title">tl</span>
  </a>
  <a class="next-link" href="to_string.html">
    <span class="label">Next</span>
    <span class="title">to_string</span>
  </a>
</div>
