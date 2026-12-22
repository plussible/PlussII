<!-- pluss-hand-authored -->
<!-- pluss-signature-hash: f1d063783034 -->

# Registry::to_json

[Back to Registry API Reference](../../registry_api_reference)

## Signature

```cpp
std::string pluss::scribble::Registry::to_json() const
```

## What It Does

Describes the registry as JSON text: its type, the number of tracks and states, the track names and each track's kind, type and values. It is a description for reading and logging; to write data that can be loaded again use `save_json`.

## Parameters

None.

## Returns

The JSON text.

## Errors

Never raises: a registry without a value gives `{ "_type": "Registry", "defined": false }`.

## Practical Examples

### Example 1

A registry as a description in JSON: its type, sizes, track names and the values of each track.

<!-- example: scribble/reference/registry/to_json_1.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"city", Slot(pluss::make_note({"Accra", "Tema", "Ho", "Wa"}))},
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
  });
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Registry",
  "defined": true,
  "nfields": 2,
  "fields": {
    "city": {
  "_type": "Slot",
  "defined": true,
  "size": 4,
  "values": [
    "Note[numel=1]",
    "Note[numel=1]",
    "Note[numel=1]",
    "Note[numel=1]"
  ]
},
    "score": {
  "_type": "Slot",
  "defined": true,
  "size": 4,
  "values": [
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]"
  ]
}
  }
}
```
<!-- /example -->

### Example 2

Tracks of different lengths report the shortest and longest instead of one count.

<!-- example: scribble/reference/registry/to_json_2.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;
using pluss::scribble::Slot;

int main() {
  const auto data = Registry({
      {"score", Slot(pluss::make_series({3.0, 1.0, 4.0, 2.0}))},
      {"visits", Slot(pluss::make_series({10.0, 20.0}))},
  });
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{
  "_type": "Registry",
  "defined": true,
  "nfields": 2,
  "fields": {
    "score": {
  "_type": "Slot",
  "defined": true,
  "size": 4,
  "values": [
    "Series[float64]",
    "Series[float64]",
    "Series[float64]",
    "Series[float64]"
  ]
},
    "visits": {
  "_type": "Slot",
  "defined": true,
  "size": 2,
  "values": [
    "Series[float64]",
    "Series[float64]"
  ]
}
  }
}
```
<!-- /example -->

### Example 3

A registry without a value.

<!-- example: scribble/reference/registry/to_json_3.cpp -->
```cpp
#include <pluss/pluss.h>

#include <iostream>

using pluss::scribble::Registry;

int main() {
  Registry data;
  std::cout << data.to_json() << "\n";
  return 0;
}
```

Output

```text
{ "_type": "Registry", "defined": false }
```
<!-- /example -->

## See Also

- [`from_json`](from_json.md): build a registry from records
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
