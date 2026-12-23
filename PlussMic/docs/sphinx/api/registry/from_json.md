<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: 151ab6c2a925 -->

# Registry::from_json

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
static pluss::scribble::Registry pluss::scribble::Registry::from_json(std::string_view json_text)
```

## What It Does

Builds a registry from JSON text holding a list of records, the form `save_json` writes.

## Parameters

| Parameter | Meaning |
|---|---|
| `json_text` | A JSON list of records (objects with the same tracks). |

## Returns

A new `Registry`.

## Errors

Raises `pluss::Error` when the registry was declared without a value.

## Practical Examples

### Example 1

Records become tracks: each track is one track, each record one state.

<!-- example: scribble/reference/registry/from_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const auto data = Registry::from_json(R"([{"id": 1, "city": "Accra"}, {"id": 2, "city": "Tema"}])");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 2      | [1, 2]
city  | Note   | 2      | [Accra, Tema]
========================================================================================================================
```
<!-- /example -->

### Example 2

A track a record lacks is missing for that record.

<!-- example: scribble/reference/registry/from_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const auto data = Registry::from_json(R"([{"id": 1, "city": "Accra"}, {"id": 2}])");
  std::cout << data << "\n";
  return 0;
}
```

Output

```text
========================================================================================================================
scribble::Registry  tracks=2
states=2
------------------------------------------------------------------------------------------------------------------------
track | ptype  | states | preview
------------------------------------------------------------------------------------------------------------------------
id    | Series | 2      | [1, 2]
city  | Note   | 2      | [Accra, NULL]
========================================================================================================================
```
<!-- /example -->

### Example 3

Number tracks become numbers, text tracks text.

<!-- example: scribble/reference/registry/from_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  const auto data = Registry::from_json(R"([{"id": 1, "price": 2.5, "city": "Accra"}])");
  std::cout << data.dtypes() << "\n";
  return 0;
}
```

Output

```text
0  Series<int64>
1  Series<float64>
2  Note<utf8>
ptype: Note
```
<!-- /example -->

### Example 4

An error: the text must be JSON.

<!-- example: scribble/reference/registry/from_json_4.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  try {
    std::cout << Registry::from_json("not json") << "\n";
  } catch (const pluss::Error& e) {
    std::cout << "from_json: " << e.message() << "\n";
  }
  return 0;
}
```

Output

```text
from_json: loader::read_json_raw_batch: invalid keyword
```
<!-- /example -->

## See Also

- [`load_json`](load_json.md): read a file
- [`to_json`](to_json.md): describe a registry as JSON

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
